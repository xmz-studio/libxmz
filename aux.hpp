/*
 * aux.hpp
 * Copyright (c) 2026 XMZ Studio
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

#ifndef LIBXMZ_AUX_HPP
#define LIBXMZ_AUX_HPP
#include <string>
#include <string_view>
#include <filesystem>
#include <limits.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <mutex>
#include <unordered_set>
#include <system_error>
#include <errno.h>
#if defined(__OBJC__) && defined(__APPLE__)
#import <Foundation/Foundation.h>
#endif

namespace xmz::aux {
	inline const char *to_cstr(const std::string& s)
	{
		static std::mutex mtx;
		static std::unordered_set<std::string> cache;
		std::lock_guard<std::mutex> lk(mtx);
		auto it = cache.insert(s).first;
		return it->c_str();
	}
#if defined(__OBJC__) && defined(__APPLE__)
	inline NSString *to_NSString(const std::string &s)
	{ return [NSString stringWithUTF8String:s.c_str()]; }
	inline constexpr auto& to_nsstr = to_NSString;

	inline std::string to_string(NSString *s)
	{
		if (!s) return {};
		const char *utf8 = [s UTF8String];
		return utf8 ? std::string(utf8) : std::string();
	}
	inline constexpr auto& to_str = to_string;

	inline const char *to_cstr(NSString *s)
	{
		if (!s) return nullptr;
		return to_cstr(std::string([s UTF8String]));
	}
#endif

	inline long long get_file_size(std::string_view path)
	{
		try {
			return static_cast<long long>(
					std::filesystem::file_size(std::filesystem::path(path)));
		}
		catch (const std::filesystem::filesystem_error&) {
			return -1;
		}
	}

	inline long long get_file_size(std::string_view path, std::error_code& ec) noexcept
	{
		ec.clear();
		auto sz = std::filesystem::file_size(std::filesystem::path(path), ec);
		if (ec) return -1;
		return static_cast<long long>(sz);
	}

	namespace _ {
		inline bool stat_ok(std::string_view path,
							struct stat& st,
							int (*fn)(const char*, struct stat*))
		{
			std::string buf(path);
			return fn(buf.c_str(), &st) == 0;
		}
		inline int stat_ec(std::string_view path,
						   struct stat& st,
						   int (*fn)(const char*, struct stat*),
						   std::error_code& ec)
		{
			ec.clear();
			std::string buf(path);
			if (fn(buf.c_str(), &st) == 0)
				return 0;
			int e = errno;
			if (e == ENOENT || e == ENOTDIR)
				return -1;
			ec = std::error_code(e, std::system_category());
			return -2;
		}
	} /* namespace _ */

	inline bool exist(std::string_view path)
	{
		struct stat st;
		return _::stat_ok(path, st, ::stat);
	}

	inline bool is_dir(std::string_view path)
	{
		struct stat st;
		return _::stat_ok(path, st, ::stat) && S_ISDIR(st.st_mode);
	}

	inline bool is_file(std::string_view path)
	{
		struct stat st;
		return _::stat_ok(path, st, ::stat) && S_ISREG(st.st_mode);
	}

	inline bool is_link(std::string_view path)
	{
		struct stat st;
		return _::stat_ok(path, st, ::lstat) && S_ISLNK(st.st_mode);
	}

	inline bool path_exist(std::string_view path) { return exist(path); }

	inline std::string resolveln(std::string_view path)
	{
		char resolved_path[PATH_MAX];
		std::string buf(path);
		if (realpath(buf.c_str(), resolved_path) != nullptr)
			return std::string(resolved_path);
		return buf;
	}

	inline bool exist(std::string_view path, std::error_code& ec) noexcept
	{
		struct stat st;
		int r = _::stat_ec(path, st, ::stat, ec);
		if (r == -2) return false;
		return r == 0;
	}

	inline bool is_dir(std::string_view path, std::error_code& ec) noexcept
	{
		struct stat st;
		int r = _::stat_ec(path, st, ::stat, ec);
		if (r != 0) return false;
		if (!S_ISDIR(st.st_mode)) {
			ec = std::make_error_code(std::errc::not_a_directory);
			return false;
		}
		return true;
	}

	inline bool is_file(std::string_view path, std::error_code& ec) noexcept
	{
		struct stat st;
		int r = _::stat_ec(path, st, ::stat, ec);
		if (r != 0) return false;
		if (!S_ISREG(st.st_mode)) {
			ec = std::make_error_code(std::errc::not_a_regular_file);
			return false;
		}
		return true;
	}

	inline bool is_link(std::string_view path, std::error_code& ec) noexcept
	{
		struct stat st;
		int r = _::stat_ec(path, st, ::lstat, ec);
		if (r != 0) return false;
		if (!S_ISLNK(st.st_mode)) {
			ec = std::make_error_code(std::errc::not_a_symlink);
			return false;
		}
		return true;
	}

	inline std::string resolveln(std::string_view path,
								 std::error_code& ec) noexcept
	{
		ec.clear();
		char resolved_path[PATH_MAX];
		std::string buf;

		try { buf.assign(path.data(), path.size()); }
		catch (...) {
			ec = std::make_error_code(std::errc::not_enough_memory);
			return {};
		}

		if (realpath(buf.c_str(), resolved_path) != nullptr)
        return std::string(resolved_path);

		int e = errno;
		ec = std::error_code(e, std::system_category());
		return {};
	}

	__attribute__((deprecated)) inline std::string
	resolve_path(std::string_view path)
	{ return resolveln(path); }

	template<typename T>
	__attribute__((deprecated)) inline std::string
	parselink(const T& path) { return resolve_path(path); }

} /* namespace xmz::aux */
#endif /* LIBXMZ_AUX_HPP */

