/*
 * log.hpp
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

#ifndef LIBXMZ_LOG_HPP
#define LIBXMZ_LOG_HPP
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include "color.hpp"
#include "io.hpp"
#include "time.hpp"

namespace xmz {
	namespace log {
		namespace lv {
			/* log level macros */
			inline const std::string EMERG = "[Emerg]:";
			inline const std::string ALERT = "[Alert]:";
			inline const std::string CRIT = "[Crit]:";
			inline const std::string ERROR = "[Error]:";
			inline const std::string WARN = "[Warn]:";
			inline const std::string NOTICE = "[Notice]:";
			inline const std::string INFO = "[Info]:";
			inline const std::string DEBUG = "[Debug]:";
			inline const std::string KEEP =
			    "[Keep]:"; // no definition for the time being

			inline const std::string emerg =
			    xmz::color::TRBWC + EMERG + xmz::color::NC;
			inline const std::string alert =
			    xmz::color::RBYC + ALERT + xmz::color::NC;
			inline const std::string crit =
			    xmz::color::RBWC + CRIT + xmz::color::NC;
			inline const std::string error =
			    xmz::color::RED + ERROR + xmz::color::NC;
			inline const std::string warn =
			    xmz::color::YELLOW + WARN + xmz::color::NC;
			inline const std::string notice =
			    xmz::color::CYAN + NOTICE + xmz::color::NC;
			inline const std::string info =
			    xmz::color::GREEN + INFO + xmz::color::NC;
			inline const std::string debug =
			    xmz::color::GRAY + DEBUG + xmz::color::NC;
		} /* namespace lv */

		inline std::string get_time()
		{
			return "[" + xmz::get_time_str() + "]:";
		}

		template <typename... Args>
		inline void emerg(const Args &...args)
		{
			xmz::perrln(xmz::log::lv::emerg, get_time(), args...);
		}

		template <typename... Args>
		inline void alert(const Args &...args)
		{
			xmz::perrln(xmz::log::lv::alert, get_time(), args...);
		}

		template <typename... Args>
		inline void crit(const Args &...args)
		{
			xmz::perrln(xmz::log::lv::crit, get_time(), args...);
		}

		template <typename... Args>
		inline void error(const Args &...args)
		{
			xmz::perrln(xmz::log::lv::error, get_time(), args...);
		}

		template <typename... Args>
		inline void warn(const Args &...args)
		{
			xmz::perrln(xmz::log::lv::warn, get_time(), args...);
		}

		template <typename... Args>
		inline void notice(const Args &...args)
		{
			xmz::perrln(xmz::log::lv::notice, get_time(), args...);
		}

		template <typename... Args>
		inline void info(const Args &...args)
		{
			xmz::println(xmz::log::lv::info, get_time(), args...);
		}

		template <typename... Args>
		inline void debug(const Args &...args)
		{
			xmz::perrln(xmz::log::lv::debug, get_time(), args...);
		}

		inline constexpr auto err = [](const std::string &msg) { error(msg); };

		template <typename... Args>
		inline void
		custom(const int fd, const std::string &tag, const Args &...args)
		{
			xmz::fprintln(fd, "[" + tag + "]", args...);
		}
	} /* namespace log */
} // namespace xmz
#endif /* LIBXMZ_LOG_HPP */
