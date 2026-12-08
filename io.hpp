/*
 * io.hpp
 * Copyright (c) 2026 XMZ Studio and xhz <xhzer@outlook.com> and amzxus <amzxus@outlook.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 3 of the License.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/lgpl-3.0.html>.
 */

#ifndef LIBXMZ_IO_HPP
#define LIBXMZ_IO_HPP
#include <unistd.h>
#include <string.h>
#include <string>
#include <errno.h>
#include <system_error>
#include <mutex>
#include <vector>
#include <unordered_map>
#include <memory>
#include <stddef.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/time.h>
#include <type_traits>
#if __cplusplus >= 202002L && __has_include(<format>)
#   include <format>
#   ifdef __cpp_lib_format
#       define _LIBXMZ_HAS_STD_FORMAT 1
#   else
#       define _LIBXMZ_HAS_STD_FORMAT 0
#       include <sstream>
#       include <iomanip>
#   endif
#else
#   define _LIBXMZ_HAS_STD_FORMAT 0
#   include <sstream>
#   include <iomanip>
#endif

namespace xmz {
    namespace io {
        inline constexpr int fin  = 0;
        inline constexpr int fout = 1;
        inline constexpr int ferr = 2;
#if defined(LIBXMZ_IO_NO_AUTO_SPACE) && (LIBXMZ_IO_NO_AUTO_SPACE)
            inline constexpr bool no_auto_space = true;
#else
            inline constexpr bool no_auto_space = false;
#endif
        class io_error : public std::system_error {
        public:
            explicit io_error(const std::string& message)
                : std::system_error(errno, std::generic_category(), message) {}
            explicit io_error(int error_code, const std::string& message)
                : std::system_error(error_code, std::generic_category(), message) {}
        };

        inline constexpr size_t LINEAR_BUFFER_SIZE      = 4096;
        inline constexpr int    DEFAULT_FLUSH_TIMEOUT_MS = 100;
        inline constexpr int    MAX_FLUSH_RETRIES       = 10;

        class fd_buffer {
        public:
            explicit fd_buffer(int f, size_t cap = LINEAR_BUFFER_SIZE) : fd_(f), closed_(false), cap_(f == 2 ? 1 : cap)
            {
                if (fd_ < 0)
                    throw io_error("Invalid file descriptor");
                if (::fcntl(fd_, F_GETFL, 0) == -1)
                    throw io_error("Failed to get fd flags");
                if (cap_ == 0) cap_ = LINEAR_BUFFER_SIZE;
                buf_.reserve(cap_);
            }

            ~fd_buffer()
            {
                try { flush(DEFAULT_FLUSH_TIMEOUT_MS); } catch (...) {}
                if (fd_ > 2 && !closed_) ::close(fd_);
            }

            fd_buffer(const fd_buffer&) = delete;
            fd_buffer& operator=(const fd_buffer&) = delete;

            bool write_all(const void* data, size_t count,
                           int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
            {
                if (count == 0) return true;
                if (closed_) throw io_error("File descriptor is closed");
                if (!data)   throw io_error("null buffer pointer");

                std::lock_guard<std::mutex> lk(mtx_);
                return write_locked(static_cast<const char*>(data), count, timeout_ms);
            }

            void write_string(const std::string& s,
                              int t = DEFAULT_FLUSH_TIMEOUT_MS)
            { write_all(s.data(), s.size(), t); }

            void write_cstr(const char* s,
                            int t = DEFAULT_FLUSH_TIMEOUT_MS)
            {
                if (!s) throw io_error("null string pointer");
                write_all(s, ::strlen(s), t);
            }

            bool flush(int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
            {
                std::lock_guard<std::mutex> lk(mtx_);
                return flush_locked(timeout_ms);
            }

            void flush_force(int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
            {
                std::lock_guard<std::mutex> lk(mtx_);
                while (!flush_locked(timeout_ms)) { /* continue to retry until empty or fd error */ }
            }

            size_t buffer_size()  const		{ return buf_.size(); }
            bool   buffer_empty() const		{ return buf_.empty(); }
            size_t bytes_written() const	{ return total_written_; }
            int    get_fd()       const		{ return fd_; }
            bool   is_closed()    const		{ return closed_; }

            void close_fd()
            {
                std::lock_guard<std::mutex> lk(mtx_);
                if (closed_) return;
                try { flush_locked(DEFAULT_FLUSH_TIMEOUT_MS); } catch (...) {}
                if (fd_ > 2) ::close(fd_);
                closed_ = true;
            }

            void add_ref()     {}
            void release_ref() {}
        private:
            bool write_locked(const char* p, size_t n, int timeout_ms)
            {
                if (n >= cap_) {
                    if (!flush_locked(timeout_ms)) return false;
                    return write_all_raw(p, n, timeout_ms);
                }

                size_t space = cap_ - buf_.size();
                if (n <= space) {
                    buf_.insert(buf_.end(), p, p + n);
                    return true;
                }

                if (!flush_locked(timeout_ms)) return false;
                buf_.insert(buf_.end(), p, p + n);
                return true;
            }

            bool flush_locked(int timeout_ms)
            {
                if (buf_.empty()) return true;

                int retries = 0;
                size_t off = 0;
                while (off < buf_.size()) {
                    ssize_t w = ::write(fd_, buf_.data() + off, buf_.size() - off);
                    if (w > 0) {
                        off += static_cast<size_t>(w);
                        total_written_ += static_cast<size_t>(w);
                        retries = 0;
                        continue;
                    }
                    if (w < 0 && errno == EINTR) continue;
                    if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                        if (!wait_writable(timeout_ms)) {
                            if (++retries >= MAX_FLUSH_RETRIES) {
                                buf_.erase(buf_.begin(), buf_.begin() + off);
                                return false;
                            }
                            continue;
                        }
                        continue;
                    }
                    buf_.erase(buf_.begin(), buf_.begin() + off);
                    return false;
                }

                buf_.clear();
                return true;
            }

            bool write_all_raw(const char* p, size_t count, int timeout_ms)
            {
                size_t off = 0;
                while (off < count) {
                    ssize_t w = ::write(fd_, p + off, count - off);
                    if (w > 0) {
                        off += static_cast<size_t>(w);
                        total_written_ += static_cast<size_t>(w);
                        continue;
                    }
                    if (w < 0 && errno == EINTR) continue;
                    if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                        if (!wait_writable(timeout_ms)) return false;
                        continue;
                    }
                    return false;
                }
                return true;
            }

            bool wait_writable(int timeout_ms)
            {
                struct pollfd pfd{};
                pfd.fd     = fd_;
                pfd.events = POLLOUT;
                int r;
                do r = ::poll(&pfd, 1, timeout_ms);
                while (r < 0 && errno == EINTR);
                return r > 0 && (pfd.revents & POLLOUT);
            }

            int    fd_;
            bool   closed_;
            size_t cap_;

            mutable std::mutex mtx_;
            std::vector<char>  buf_;
            size_t total_written_ = 0;
        };

        class buffer_manager {
        public:
            static buffer_manager& instance()
            {
                static buffer_manager inst;
                return inst;
            }

            std::shared_ptr<fd_buffer> get_buffer(int fd)
            {
                std::lock_guard<std::mutex> lk(mtx_);
                auto it = buffers_.find(fd);
                if (it != buffers_.end() && !it->second->is_closed())
                    return it->second;
                auto b = std::make_shared<fd_buffer>(fd);
                buffers_[fd] = b;
                return b;
            }

            bool flush_fd(int fd, int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
            {
                std::shared_ptr<fd_buffer> b;
                {
                    std::lock_guard<std::mutex> lk(mtx_);
                    auto it = buffers_.find(fd);
                    if (it == buffers_.end()) return true;
                    b = it->second;
                }
                return b->flush(timeout_ms);
            }

            void flush_all(int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
            {
                std::vector<std::shared_ptr<fd_buffer>> snapshot;
                {
                    std::lock_guard<std::mutex> lk(mtx_);
                    snapshot.reserve(buffers_.size());
                    for (auto& kv : buffers_) snapshot.push_back(kv.second);
                }
                for (auto& b : snapshot) b->flush(timeout_ms);
            }

            void close_fd(int fd)
            {
                std::shared_ptr<fd_buffer> b;
                {
                    std::lock_guard<std::mutex> lk(mtx_);
                    auto it = buffers_.find(fd);
                    if (it == buffers_.end()) return;
                    b = it->second;
                    buffers_.erase(it);
                }
                b->close_fd();
            }

            ~buffer_manager()
            {
                std::vector<std::shared_ptr<fd_buffer>> snapshot;
                {
                    std::lock_guard<std::mutex> lk(mtx_);
                    snapshot.reserve(buffers_.size());
                    for (auto& kv : buffers_) snapshot.push_back(kv.second);
                }
                for (auto& b : snapshot) b->flush();
            }
        private:
            buffer_manager() = default;
            buffer_manager(const buffer_manager&) = delete;
            buffer_manager& operator=(const buffer_manager&) = delete;
            std::mutex mtx_;
            std::unordered_map<int, std::shared_ptr<fd_buffer>> buffers_;
        };

        inline std::shared_ptr<fd_buffer> get_buffer(int fd)
        { return buffer_manager::instance().get_buffer(fd); }

        inline void flush_all(int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
        { buffer_manager::instance().flush_all(timeout_ms); }

        inline bool flush(int fd, int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
        { return buffer_manager::instance().flush_fd(fd, timeout_ms); }

        inline void close_fd(int fd)
        { buffer_manager::instance().close_fd(fd); }

        inline bool write_all(int fd, const void* buf, size_t count,
                              int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
        { return get_buffer(fd)->write_all(buf, count, timeout_ms); }

        inline void write_string(int fd, const std::string& str,
                                 int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
        { get_buffer(fd)->write_string(str, timeout_ms); }

        inline void write_cstr(int fd, const char* str,
                               int timeout_ms = DEFAULT_FLUSH_TIMEOUT_MS)
        { get_buffer(fd)->write_cstr(str, timeout_ms); }
#if !_LIBXMZ_HAS_STD_FORMAT
        template<typename T>
        inline std::string format_fallback(const T& value)
        {
            std::ostringstream oss;
            oss << value;
            return oss.str();
        }
        template<>
        inline std::string format_fallback<std::string>(const std::string& value)
        { return value; }
        template<>
        inline std::string format_fallback<const char*>(const char* const& value)
        { return value ? std::string(value) : "(null)"; }
#endif
        template<typename T>
        inline std::string format_value(const T& value)
        {
            if constexpr (std::is_same_v<T, char>)
                return std::string(1, value);
            else if constexpr (std::is_same_v<T, const char*>)
                return std::string(value ? value : "(null)");
            else if constexpr (std::is_same_v<T, char*>)
                return std::string(value ? value : "(null)");
            else if constexpr (std::is_same_v<T, bool>)
                return value ? "true" : "false";
            else if constexpr (std::is_arithmetic_v<T>)
                return std::to_string(value);
            else
#if _LIBXMZ_HAS_STD_FORMAT
                return std::format("{}", value);
#else
                return format_fallback(value);
#endif
        }

        template<typename T>
        struct is_string_like : std::false_type {};
        template<> struct is_string_like<std::string> : std::true_type {};
        template<> struct is_string_like<const char*>  : std::true_type {};
        template<> struct is_string_like<char*>        : std::true_type {};
        template<size_t N> struct is_string_like<const char[N]> : std::true_type {};
        template<size_t N> struct is_string_like<char[N]>        : std::true_type {};

        inline void print() {}
        inline void perr()  {}
        inline void fprint(int fd) { (void)fd; }

        template<typename T>
        void print(const T& value)
        {
            if constexpr (std::is_pointer_v<T> && is_string_like<T>::value)
                if (!value) throw io_error("null string pointer");
            write_string(1, format_value(value));
        }

        template<typename T, typename... Args>
        void print(const T& first, const Args&... rest)
        {
            print(first);
            if constexpr (sizeof...(rest) > 0)
                if constexpr (!no_auto_space) write_all(1, " ", 1);
            print(rest...);
        }

        template<typename... Args>
        void println(const Args&... args)
        {
            print(args...);
            write_all(1, "\n", 1);
            flush(1);
        }

        template<typename T>
        void perr(const T& value)
        {
            if constexpr (std::is_pointer_v<T> && is_string_like<T>::value)
                if (!value) throw io_error("null string pointer");
            write_string(2, format_value(value));
        }

        template<typename T, typename... Args>
        void perr(const T& first, const Args&... rest)
        {
            perr(first);
            if constexpr (sizeof...(rest) > 0)
                if constexpr (!no_auto_space) write_all(2, " ", 1);
            perr(rest...);
        }

        template<typename... Args>
        void perrln(const Args&... args)
        {
            perr(args...);
            write_all(2, "\n", 1);
            flush(2);
        }

        template<typename T>
        void fprint(int fd, const T& value)
        {
            if (fd < 0) throw io_error("Invalid file descriptor");
            if constexpr (std::is_pointer_v<T> && is_string_like<T>::value)
                if (!value) throw io_error("null string pointer");
            write_string(fd, format_value(value));
        }

        template<typename T, typename... Args>
        void fprint(int fd, const T& first, const Args&... rest)
        {
            fprint(fd, first);
            if constexpr (sizeof...(rest) > 0)
                if constexpr (!no_auto_space) write_all(fd, " ", 1);
            fprint(fd, rest...);
        }

        template<typename... Args>
        void fprintln(int fd, const Args&... args)
        {
            fprint(fd, args...);
            write_all(fd, "\n", 1);
            flush(fd);
        }

        class scoped_fd {
        public:
            explicit scoped_fd(int f) : fd_(f)
            { if (fd_ < 0) throw io_error("Invalid file descriptor"); }

            ~scoped_fd()
            { try { if (fd_ >= 0) close_fd(fd_); } catch (...) {} }

            scoped_fd(const scoped_fd&) = delete;
            scoped_fd& operator=(const scoped_fd&) = delete;

            scoped_fd(scoped_fd&& other) noexcept : fd_(other.fd_)
            { other.fd_ = -1; }

            scoped_fd& operator=(scoped_fd&& other) noexcept
            {
                if (this != &other) {
                    if (fd_ >= 0) close_fd(fd_);
                    fd_ = other.fd_;
                    other.fd_ = -1;
                }
                return *this;
            }

            int get() const { return fd_; }
            operator int() const { return fd_; }

            void reset(int new_fd = -1)
            {
                if (fd_ >= 0) close_fd(fd_);
                if (new_fd < 0) { fd_ = -1; throw io_error("Invalid file descriptor"); }
                fd_ = new_fd;
            }
        private:
            int fd_;
        };
    } /* namespace io */
    using namespace io;
} /* namespace xmz */
#endif /* LIBXMZ_IO_HPP */

