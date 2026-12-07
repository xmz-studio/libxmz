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
#include <filesystem>
#include <limits.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <mutex>
#include <unordered_set>
#if defined(__OBJC__) && defined(__APPLE__)
#import <Foundation/Foundation.h>
#endif /* defined(__OBJC__) && defined(__APPLE__) */
namespace xmz {
    namespace aux {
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

		const char *to_cstr(NSString *s)
		{
			if (!s) return nullptr;
			return to_cstr(std::string([s UTF8String]));
		}
#endif /* defined(__OBJC__) && defined(__APPLE__) */
        inline long long get_file_size(const std::string& path)
		{
			try { return std::filesystem::file_size(path); }
			catch (const std::filesystem::filesystem_error&) { return -1; }
		}

		inline long long get_file_size(const std::string& path, std::error_code& ec) noexcept
		{
			ec.clear();
			auto sz = std::filesystem::file_size(path, ec);
			if (ec) return -1;
			return static_cast<long long>(sz);
		}

        inline bool exist(const char *path) {
            struct stat st;
            return stat(path, &st) == 0;
        }

        inline bool is_dir(const char *path) {
            struct stat st;
            if (stat(path, &st) != 0) return false;
            return S_ISDIR(st.st_mode);
        }

        inline bool is_file(const char *path) {
            struct stat st;
            if (stat(path, &st) != 0) return false;
            return S_ISREG(st.st_mode);
        }

        template<typename T>
        inline bool exist(const T& path) { return exist(path.c_str()); }
        template<typename T>
        inline bool is_dir(const T& path) { return is_dir(path.c_str()); }
        template<typename T>
        inline bool is_file(const T& path) { return is_file(path.c_str()); }
        template<typename T>
        inline bool path_exist(const T& path) { return exist(path); }

        inline std::string resolveln(const std::string& path)
        {
            char resolved_path[PATH_MAX];
            if (realpath(path.c_str(), resolved_path) != nullptr)
                return std::string(resolved_path);
            return path;
        }

        inline std::string resolveln(const char *path)
        { return resolveln(path); }

        __attribute__((deprecated)) inline std::string
        resolve_path(const std::string& path)
        { return resolveln(path); }

        __attribute__((deprecated)) inline std::string
        resolve_path(const char* path) { return resolve_path(std::string(path)); }

        template<typename T>
        __attribute__((deprecated)) inline std::string
        parselink(const T& path) { return resolve_path(path); }

    } /* namespace aux */
} /* namespace xmz */
#endif /* LIBXMZ_AUX_HPP */

