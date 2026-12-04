// SPDX-License-Identifier: GPL-2.0-or-later
#include "psx_smb.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <utility>
#include <map>
#include <sstream>
#ifndef NS2PSX_PARSE_ONLY
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <fcntl.h>
#include <new>
#include <sys/stat.h>
#include <unistd.h>
#include <memory>
#include <smb2/smb2.h>
#include <smb2/libsmb2.h>
#endif

namespace ns2smb {
static bool component(const std::string& s) {
  if (s.empty() || s.size() > 255 || s.front() == '.' ||
      s.back() == '.' || s.back() == ' ') return false;
  return std::none_of(s.begin(), s.end(), [](unsigned char c) {
    return c < 32 || c == 127 || c == '/' || c == '\\' || c == ':' ||
           c == '"' || c == '<' || c == '>' || c == '|' || c == '*' || c == '?';
  });
}
static std::string extension(const std::string& name) {
  if (name.size() <= 4 || name[name.size()-4] != '.') return {};
  std::string suffix = name.substr(name.size()-3);
  for (auto& c : suffix) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return suffix;
}
bool game_name(const std::string& name) {
  if (!component(name)) return false;
  const auto suffix = extension(name);
  return suffix == "chd" || suffix == "pbp";
}
bool valid_game_header(const std::string& name, const std::uint8_t* data,
                       std::size_t count, std::uint64_t file_size) {
  if (!data || file_size < 40 || file_size > max_rom || count > file_size || !game_name(name)) return false;
  if (extension(name) == "chd") {
    if (count < 16 || std::memcmp(data, "MComprHD", 8) != 0) return false;
    auto be = [&](std::size_t at) {
      return (std::uint32_t(data[at]) << 24) | (std::uint32_t(data[at+1]) << 16) |
             (std::uint32_t(data[at+2]) << 8) | std::uint32_t(data[at+3]);
    };
    const auto len = be(8), version = be(12);
    constexpr std::uint32_t chd_sizes[] = {0, 76, 80, 120, 108, 124};
    return version >= 1 && version <= 5 && len == chd_sizes[version] && len < file_size;
  }
  constexpr std::uint8_t magic[] = {0, 'P', 'B', 'P'};
  if (count < 40 || std::memcmp(data, magic, 4) != 0) return false;
  std::uint32_t minimum = 40;
  for (std::size_t i = 8; i < 40; i += 4) {
    const auto offset = std::uint32_t(data[i]) | (std::uint32_t(data[i+1]) << 8) |
                        (std::uint32_t(data[i+2]) << 16) | (std::uint32_t(data[i+3]) << 24);
    if (offset < minimum || offset >= file_size) return false;
    minimum = offset;
  }
  return true;
}
static bool ipv4(const std::string& s) {
  size_t start = 0;
  for (int part = 0; part < 4; ++part) {
    const auto end = s.find('.', start);
    if ((part == 3) != (end == std::string::npos)) return false;
    const auto seg = s.substr(start, end - start);
    if (seg.empty() || seg.size() > 3 || (seg.size() > 1 && seg[0] == '0')) return false;
    int n = 0;
    for (char c : seg) { if (c < '0' || c > '9') return false; n = n * 10 + c - '0'; }
    if (n > 255) return false;
    if (part != 3) start = end + 1;
  }
  return true;
}
static bool components(const std::string& s) {
  if (s.empty()) return false;
  std::size_t at = 0;
  for (;;) {
    const auto slash = s.find('/', at);
    if (!component(s.substr(at, slash - at))) return false;
    if (slash == std::string::npos) return true;
    at = slash + 1;
  }
}
static bool valid_config(const Config& cfg) {
  auto credential = [](const std::string& s) {
    return s.size() <= 512 && std::none_of(s.begin(), s.end(),
      [](unsigned char c) { return c < 32 || c == 127; });
  };
  return ipv4(cfg.host) && component(cfg.share) &&
         cfg.folder.size() <= 512 && (cfg.folder.empty() || components(cfg.folder)) &&
         !cfg.user.empty() && credential(cfg.user) && !cfg.password.empty() &&
         credential(cfg.password) && credential(cfg.domain);
}
bool parse(const std::string& text, Config& output) {
  if (text.empty() || text.size() > 4096) return false;
  std::map<std::string, std::string> values;
  std::istringstream input(text);
  std::string line;
  while (std::getline(input, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line[0] == '#') continue;
    auto eq = line.find('=');
    if (eq == std::string::npos) return false;
    auto key = line.substr(0, eq), value = line.substr(eq + 1);
    if (!((key == "host") || (key == "share") || (key == "folder") || (key == "user") ||
          (key == "password") || (key == "domain")) || value.size() > 512 ||
        std::any_of(value.begin(), value.end(), [](unsigned char c) { return c < 32 || c == 127; }) ||
        !values.emplace(key, value).second) return false;
  }
  Config cfg{values["host"],values["share"],values["folder"],values["user"],values["password"],values["domain"]};
  if (!valid_config(cfg)) return false;
  output = std::move(cfg);
  return true;
}

#ifndef NS2PSX_PARSE_ONLY
using Session = std::unique_ptr<smb2_context, decltype(&smb2_destroy_context)>;
static Session connect(const Config& cfg) {
  Session s(nullptr, smb2_destroy_context);
  if (!valid_config(cfg)) return s;
  s.reset(smb2_init_context());
  if (!s) return s;
  smb2_set_timeout(s.get(), 8);
  smb2_set_version(s.get(), SMB2_VERSION_ANY);
  smb2_set_security_mode(s.get(), SMB2_NEGOTIATE_SIGNING_ENABLED | SMB2_NEGOTIATE_SIGNING_REQUIRED);
  smb2_set_sign(s.get(), 1);
  smb2_set_authentication(s.get(), SMB2_SEC_NTLMSSP);
  if (!cfg.domain.empty()) smb2_set_domain(s.get(), cfg.domain.c_str());
  smb2_set_password(s.get(), cfg.password.c_str());
  if (smb2_connect_share(s.get(), cfg.host.c_str(), cfg.share.c_str(), cfg.user.c_str()) != 0) s.reset();
  return s;
}
bool games(const Config& cfg, std::vector<std::string>& out) {
  out.clear();
  auto s = connect(cfg);
  if (!s) return false;
  auto* dir = smb2_opendir(s.get(), cfg.folder.c_str());
  if (!dir) return false;
  for (unsigned i = 0; i < 8192 && out.size() < 1024; ++i) {
    auto* entry = smb2_readdir(s.get(), dir);
    if (!entry) break;
    if (entry->name && entry->st.smb2_type == SMB2_TYPE_FILE &&
        !(entry->st.smb2_attributes & SMB2_FILE_ATTRIBUTE_REPARSE_POINT) &&
        entry->st.smb2_size >= 40 && entry->st.smb2_size <= max_rom && game_name(entry->name))
      out.emplace_back(entry->name);
  }
  smb2_closedir(s.get(), dir);
  std::sort(out.begin(),out.end());
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return true;
}
static bool file_status(const smb2_stat_64& st) {
  return st.smb2_type == SMB2_TYPE_FILE && !(st.smb2_attributes & SMB2_FILE_ATTRIBUTE_REPARSE_POINT)
      && st.smb2_size >= 40 && st.smb2_size <= max_rom;
}

static bool missing(const std::string& name) {
  struct stat st {};
  return ::stat(name.c_str(), &st) < 0 && errno == ENOENT;
}

class Partial {
  const std::string path_;
  int fd_ = -1;
  bool owns_ = false;
 public:
  Partial(const std::string& target) : path_(target + ".part") {
    fd_ = ::open(path_.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
    owns_ = fd_ >= 0;
  }
  Partial(const Partial&) = delete;
  Partial& operator=(const Partial&) = delete;
  ~Partial() {
    if (fd_ >= 0) ::close(fd_);
    if (owns_) ::unlink(path_.c_str());
  }
  bool ready() const { return fd_ >= 0; }
  bool append(const std::uint8_t* data, std::size_t remaining) {
    while (remaining > 0) {
      const auto wrote = ::write(fd_, data, remaining);
      if (wrote < 0 && errno == EINTR) continue;
      if (wrote <= 0 || static_cast<std::size_t>(wrote) > remaining) return false;
      data += wrote;
      remaining -= static_cast<std::size_t>(wrote);
    }
    return true;
  }
  bool publish(const std::string& target) {
    const bool flushed = ::fsync(fd_) == 0;
    const bool closed = ::close(fd_) == 0;
    fd_ = -1;
    if (!flushed || !closed || !missing(target) || ::rename(path_.c_str(), target.c_str()) != 0) return false;
    owns_ = false;
    return true;
  }
};

bool download_game(const Config& cfg, const std::string& name, const std::string& sd_path,
                   std::atomic<std::uint64_t>* bytes_written, std::atomic<std::uint64_t>* total_bytes,
                   const std::atomic<bool>* cancel, const CachedDisc* cached,
                   DiscStamp* stamp, bool* reused) {
  if(stamp)*stamp={};
  if(reused)*reused=false;
  auto publish = [](std::atomic<std::uint64_t>* out, std::uint64_t n) {
    if (out) out->store(n, std::memory_order_relaxed);
  };
  publish(bytes_written, 0);
  publish(total_bytes, 0);
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(30);
  auto stopped = [&]() {
    return (cancel && cancel->load(std::memory_order_relaxed)) || std::chrono::steady_clock::now() >= deadline;
  };
  constexpr char sd_prefix[] = "sdmc:/";
  if (stopped() || !game_name(name) || sd_path.size() > 900 ||
      sd_path.compare(0, sizeof(sd_prefix)-1, sd_prefix) != 0 ||
      !components(sd_path.substr(sizeof(sd_prefix)-1)) || extension(sd_path) != extension(name) ||
      !missing(sd_path) || !missing(sd_path + ".part")) return false;

  auto s = connect(cfg);
  if (!s || stopped()) return false;
  const auto path = cfg.folder.empty() ? name : cfg.folder + "/" + name;
  auto close_file = [&s](smb2fh* file) { if (file) smb2_close(s.get(), file); };
  std::unique_ptr<smb2fh, decltype(close_file)> file(smb2_open(s.get(), path.c_str(), O_RDONLY), close_file);
  if (!file || stopped()) return false;
  smb2_stat_64 before{};
  if (smb2_fstat(s.get(), file.get(), &before) != 0 || !file_status(before) || stopped()) return false;
  publish(total_bytes, before.smb2_size);

  auto stamp_of=[](const smb2_stat_64& st){
    return DiscStamp{st.smb2_size,st.smb2_mtime,st.smb2_mtime_nsec,st.smb2_ctime,st.smb2_ctime_nsec};
  };
  const auto current=stamp_of(before);
  constexpr std::uint32_t max_chunk = 1024 * 1024;
  const auto limit = std::min(max_chunk, smb2_get_max_read_size(s.get()));
  if (limit == 0) return false;
  // Verify content before creating a local partial file; extensions alone are not trusted.
  std::array<std::uint8_t, 40> header{};
  std::uint64_t offset = 0;
  while (offset < header.size() && !stopped()) {
    const auto count = static_cast<std::uint32_t>(std::min<std::uint64_t>(limit, header.size() - offset));
    const int got = smb2_pread(s.get(), file.get(), header.data() + offset, count, offset);
    if (got <= 0 || static_cast<std::uint32_t>(got) > count) return false;
    offset += static_cast<std::uint64_t>(got);
  }
  if (stopped() || !valid_game_header(name, header.data(), header.size(), before.smb2_size)) return false;
  if(cached && reused && cached->stamp.matches(current)){
    struct stat st{};
    if(::stat(cached->path.c_str(),&st)==0 && S_ISREG(st.st_mode) &&
       static_cast<std::uint64_t>(st.st_size)==current.size){
      std::array<std::uint8_t,40> local{};
      if(auto* f=std::fopen(cached->path.c_str(),"rb")){
        const auto n=std::fread(local.data(),1,local.size(),f);
        std::fclose(f);
        if(n==local.size() && local==header){
          smb2_stat_64 checked{};
          if(smb2_fstat(s.get(),file.get(),&checked)!=0 || !file_status(checked) ||
             !current.matches(stamp_of(checked)) ||
             smb2_close(s.get(),file.release())!=0 || stopped())return false;
          publish(bytes_written,current.size);
          if(stamp)*stamp=current;
          *reused=true;
          return true;
        }
      }
    }
  }
  std::unique_ptr<std::uint8_t[]> buffer(new (std::nothrow) std::uint8_t[limit]);
  if (!buffer) return false;
  Partial partial(sd_path);
  if (!partial.ready() || !partial.append(header.data(), header.size())) return false;
  publish(bytes_written, offset);

  while (offset < before.smb2_size && !stopped()) {
    const auto count = static_cast<std::uint32_t>(std::min<std::uint64_t>(limit, before.smb2_size - offset));
    const int got = smb2_pread(s.get(), file.get(), buffer.get(), count, offset);
    if (got <= 0 || static_cast<std::uint32_t>(got) > count || stopped() ||
        !partial.append(buffer.get(), static_cast<std::size_t>(got))) return false;
    offset += static_cast<std::uint64_t>(got);
    publish(bytes_written, offset);
  }
  if (stopped() || offset != before.smb2_size) return false;

  // Catch a changing server-side object instead of publishing fewer/mixed bytes.
  smb2_stat_64 after{};
  if (smb2_fstat(s.get(), file.get(), &after) != 0 || !file_status(after) ||
      before.smb2_size != after.smb2_size || before.smb2_mtime != after.smb2_mtime ||
      before.smb2_mtime_nsec != after.smb2_mtime_nsec || before.smb2_ctime != after.smb2_ctime ||
      before.smb2_ctime_nsec != after.smb2_ctime_nsec) return false;
  if (smb2_close(s.get(), file.release()) != 0 || stopped()) return false;
  if(!partial.publish(sd_path))return false;
  if(stamp)*stamp=current;
  return true;
}
#endif
}
