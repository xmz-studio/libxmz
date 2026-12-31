/*
 * objcxx-ext.hpp
 * Created by xhzer <xhzer@outlook.com> and amzxus <amzxus@outlook.com> on 2026-12-17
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

#ifndef LIBXMZ_OBJCXX_EXT_HPP
#define LIBXMZ_OBJCXX_EXT_HPP
#if defined(__OBJC__) && defined(__APPLE__)
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#import <Foundation/Foundation.h>
#import <objc/message.h>
#import <objc/objc-sync.h>
#import <objc/runtime.h>

extern "C" {
void *objc_autoreleasePoolPush(void);
void objc_autoreleasePoolPop(void *pool);
void *objc_msgSendSuper2(struct objc_super *super, SEL op, ...);
#if defined(__x86_64__) && !defined(__arm64__)
void objc_msgSendSuper2_stret(struct objc_super *super, SEL op, ...);
long double objc_msgSendSuper_fpret(struct objc_super *super, SEL op, ...);
long double objc_msgSendSuper2_fpret(struct objc_super *super, SEL op, ...);
#endif
}

#include "ptr.hpp"

namespace xmz {
	namespace objcxx {
		template <typename R>
		constexpr bool needs_stret_v =
#if defined(__x86_64__) && !defined(__arm64__)
		    std::is_class_v<R> && (sizeof(R) > 16);
#else  /* !defined(__x86_64__) && defined(__arm64__) */
		    false;
#endif /* defined(__x86_64__) && !defined(__arm64__) */

		namespace _ {
			template <typename R>
			constexpr bool needs_fpret_v =
#if defined(__x86_64__) && !defined(__arm64__)
			    std::is_same_v<std::decay_t<R>, long double>;
#else  /* !defined(__x86_64__) && defined(__arm64__) */
			    false;
#endif /* defined(__x86_64__) && !defined(__arm64__) */
			template <typename T>
			constexpr bool is_msg_abi_safe_v =
			    std::is_void_v<std::decay_t<T>> ||
			    std::is_pointer_v<std::decay_t<T>> ||
			    std::is_arithmetic_v<std::decay_t<T>> ||
			    std::is_enum_v<std::decay_t<T>> ||
			    (std::is_class_v<std::decay_t<T>> &&
			     std::is_trivially_copyable_v<std::decay_t<T>> &&
			     std::is_trivially_destructible_v<std::decay_t<T>>);

			template <typename R, typename... Args> struct msg_sender {
					static R send(id recv, SEL sel, Args... args)
					{
						using fn_t = R (*)(id, SEL, Args...);
						auto fn = reinterpret_cast<fn_t>(&objc_msgSend);
						return fn(recv, sel, args...);
					}
			};

#if defined(__x86_64__) && !defined(__arm64__)
			template <typename R, typename... Args> struct msg_sender_stret {
					static R send(id recv, SEL sel, Args... args)
					{
						using fn_t = void (*)(R *, id, SEL, Args...);
						auto fn = reinterpret_cast<fn_t>(&objc_msgSend_stret);
						R ret;
						fn(&ret, recv, sel, args...);
						return ret;
					}
			};

			template <typename R, typename... Args> struct msg_sender_fpret {
					static R send(id recv, SEL sel, Args... args)
					{
						using fn_t = R (*)(id, SEL, Args...);
						auto fn = reinterpret_cast<fn_t>(&objc_msgSend_fpret);
						return fn(recv, sel, args...);
					}
			};

#endif /* defined(__x86_64__) && !defined(__arm64__) */
			template <typename R, typename... Args> struct msg_sender_super {
					static R send(id receiver,
					              Class current_class,
					              SEL sel,
					              Args... args)
					{
						struct objc_super sup;
						sup.receiver = receiver;
						sup.super_class = current_class;
						using fn_t = R (*)(struct objc_super *, SEL, Args...);
						auto fn = reinterpret_cast<fn_t>(&objc_msgSendSuper2);
						return fn(&sup, sel, args...);
					}
			};

#if defined(__x86_64__) && !defined(__arm64__)
			template <typename R, typename... Args>
			struct msg_sender_super_stret {
					static R send(id receiver,
					              Class current_class,
					              SEL sel,
					              Args... args)
					{
						struct objc_super sup;
						sup.receiver = receiver;
						sup.super_class = current_class;
						using fn_t =
						    void (*)(R *, struct objc_super *, SEL, Args...);
						auto fn =
						    reinterpret_cast<fn_t>(&objc_msgSendSuper2_stret);
						R ret;
						fn(&ret, &sup, sel, args...);
						return ret;
					}
			};

			template <typename R, typename... Args>
			struct msg_sender_super_fpret {
					static R send(id receiver,
					              Class current_class,
					              SEL sel,
					              Args... args)
					{
						struct objc_super sup;
						sup.receiver = receiver;
						sup.super_class = current_class;
						using fn_t = R (*)(struct objc_super *, SEL, Args...);
						auto fn =
						    reinterpret_cast<fn_t>(&objc_msgSendSuper2_fpret);
						return fn(&sup, sel, args...);
					}
			};
#endif    /* defined(__x86_64__) && !defined(__arm64__) */
		} /* namespace _ */

		template <typename R, typename... Args>
		R send_msg(id receiver, SEL sel, Args &&...args)
		{
			static_assert(
			    _::is_msg_abi_safe_v<R>,
			    "xmz::objcxx::send_msg: return type R is not ObjC msgSend ABI-safe");
			static_assert(
			    (_::is_msg_abi_safe_v<Args> && ...),
			    "xmz::objcxx::send_msg: argument type is not ObjC msgSend ABI-safe "
			    "(C++ non-trivial types cannot cross msgSend)");
			if constexpr (needs_stret_v<R>) {
#if defined(__x86_64__) && !defined(__arm64__)
				return _::msg_sender_stret<R, std::decay_t<Args>...>::send(
				    receiver, sel, std::forward<Args>(args)...);
#else  /* !defined(__x86_64__) && defined(__arm64__) */
				static_assert(
				    !sizeof(R),
				    "xmz::objcxx::send_msg: stret path unreachable on arm64");
#endif /* defined(__x86_64__) && !defined(__arm64__) */
			} else if constexpr (_::needs_fpret_v<R>) {
#if defined(__x86_64__) && !defined(__arm64__)
				return _::msg_sender_fpret<R, std::decay_t<Args>...>::send(
				    receiver, sel, std::forward<Args>(args)...);
#else  /* !defined(__x86_64__) && defined(__arm64__) */
				static_assert(
				    !sizeof(R),
				    "xmz::objcxx::send_msg: fpret path unreachable on arm64");
#endif /* defined(__x86_64__) && !defined(__arm64__) */
			} else {
				return _::msg_sender<R, std::decay_t<Args>...>::send(
				    receiver, sel, std::forward<Args>(args)...);
			}
		}

		template <typename R, typename... Args>
		R send_msg(const xmz::ptr::handle &h, SEL sel, Args &&...args)
		{
			return send_msg<R>(
			    (__bridge id)h.get(), sel, std::forward<Args>(args)...);
		}

		template <typename R, typename... Args>
		R send_msg_super(Class current_class,
		                 id receiver,
		                 SEL sel,
		                 Args &&...args)
		{
			static_assert(
			    _::is_msg_abi_safe_v<R>,
			    "xmz::objcxx::send_msg_super: return type R is not ObjC msgSendSuper ABI-safe");
			static_assert(
			    (_::is_msg_abi_safe_v<Args> && ...),
			    "xmz::objcxx::send_msg_super: argument type is not ObjC msgSendSuper ABI-safe "
			    "(C++ non-trivial types cannot cross msgSendSuper)");
			if constexpr (needs_stret_v<R>) {
#if defined(__x86_64__) && !defined(__arm64__)
				return _::msg_sender_super_stret<R, std::decay_t<Args>...>::
				    send(receiver,
				         current_class,
				         sel,
				         std::forward<Args>(args)...);
#else  /* !defined(__x86_64__) && defined(__arm64__) */
				static_assert(
				    !sizeof(R),
				    "xmz::objcxx::send_msg_super: stret path unreachable on arm64");
#endif /* defined(__x86_64__) && !defined(__arm64__) */
			} else if constexpr (_::needs_fpret_v<R>) {
#if defined(__x86_64__) && !defined(__arm64__)
				return _::msg_sender_super_fpret<R, std::decay_t<Args>...>::
				    send(receiver,
				         current_class,
				         sel,
				         std::forward<Args>(args)...);
#else  /* !defined(__x86_64__) && defined(__arm64__) */
				static_assert(
				    !sizeof(R),
				    "xmz::objcxx::send_msg_super: fpret path unreachable on arm64");
#endif /* defined(__x86_64__) && !defined(__arm64__) */
			} else {
				return _::msg_sender_super<R, std::decay_t<Args>...>::send(
				    receiver, current_class, sel, std::forward<Args>(args)...);
			}
		}

		template <typename R, typename... Args>
		R send_msg_super(Class current_class,
		                 const xmz::ptr::handle &h,
		                 SEL sel,
		                 Args &&...args)
		{
			return send_msg_super<R>(current_class,
			                         (__bridge id)h.get(),
			                         sel,
			                         std::forward<Args>(args)...);
		}

		struct autorelease_pool {
				void *pool;

				autorelease_pool()
				    : pool(objc_autoreleasePoolPush())
				{}

				~autorelease_pool()
				{
					objc_autoreleasePoolPop(pool);
				}

				autorelease_pool(const autorelease_pool &) = delete;
				autorelease_pool &operator=(const autorelease_pool &) = delete;
		};

		template <typename Fn>
		auto with_autorelease_pool(Fn &&fn) -> decltype(fn())
		{
			autorelease_pool pool;
			return std::forward<Fn>(fn)();
		}

		struct synchronized_guard {
				id obj_;

				explicit synchronized_guard(id obj)
				    : obj_(obj)
				{
					if (obj_)
						objc_sync_enter(obj_);
				}

				~synchronized_guard()
				{
					if (obj_)
						objc_sync_exit(obj_);
				}

				synchronized_guard(const synchronized_guard &) = delete;
				synchronized_guard &
				operator=(const synchronized_guard &) = delete;

				synchronized_guard(synchronized_guard &&o) noexcept
				    : obj_(o.obj_)
				{
					o.obj_ = nil;
				}

				synchronized_guard &operator=(synchronized_guard &&) = delete;
		};

		struct objc_exception : std::runtime_error {
				id exception_;

				explicit objc_exception(id e)
				    : std::runtime_error([&]() -> std::string {
					      if (!e)
						      return "unknown ObjC exception";
					      if ([e respondsToSelector:@selector(description)]) {
						      const char *s = [[e description] UTF8String];
						      if (s)
							      return s;
					      }
					      return "unknown ObjC exception";
				      }()),
				      exception_(e)
				{}
		};

		template <typename Fn> auto try_objc(Fn &&fn) -> decltype(fn())
		{
			using R = decltype(fn());
			@try {
				if constexpr (std::is_void_v<R>) {
					std::forward<Fn>(fn)();
					return;
				} else {
					return std::forward<Fn>(fn)();
				}
			} @catch (NSException *e) {
				throw objc_exception(e);
			} @catch (id e) {
				throw objc_exception(e);
			} @catch (...) {
				throw;
			}
		}
	} /* namespace objcxx */

	namespace aux {
		template <typename T> std::vector<T> to_vector(NSArray *array)
		{
			static_assert(
			    std::is_pointer_v<T>,
			    "xmz::aux::to_vector: T must be an ObjC object pointer type");
			std::vector<T> out;
			if (!array)
				return out;
			NSUInteger n = [array count];
			out.reserve(n);
			for (NSUInteger i = 0; i < n; ++i) {
				out.push_back(static_cast<T>([array objectAtIndex:i]));
			}
			return out;
		}

		inline std::vector<xmz::ptr::handle> to_vector_handles(NSArray *array)
		{
			std::vector<xmz::ptr::handle> out;
			if (!array)
				return out;
			NSUInteger n = [array count];
			out.reserve(n);
			for (NSUInteger i = 0; i < n; ++i) {
				id obj = [array objectAtIndex:i];
				out.push_back(xmz::ptr::handle(
				    xmz::ptr::make_shared_objc<xmz::ptr::ownership::retain>(
				        obj)));
			}
			return out;
		}

		template <typename T> NSArray *to_NSArray(const std::vector<T> &v)
		{
			static_assert(
			    std::is_pointer_v<T>,
			    "xmz::aux::to_NSArray: T must be an ObjC object pointer type");
			NSMutableArray *m = [NSMutableArray arrayWithCapacity:v.size()];
			for (T x : v)
				[m addObject:(id)x];
			return m;
		}

		inline NSArray *to_NSArray(const std::vector<xmz::ptr::handle> &v)
		{
			NSMutableArray *m = [NSMutableArray arrayWithCapacity:v.size()];
			for (const auto &h : v)
				[m addObject:(__bridge id)h.get()];
			return m;
		}
	} /* namespace aux */
} /* namespace xmz */
#else /* !(defined(__OBJC__) && defined(__APPLE__)) */
#error "only apple platform and use objc/objc++ code, only then can it be used"
#endif /* defined(__OBJC__) && defined(__APPLE__) */
#endif /* LIBXMZ_OBJCXX_EXT_HPP */
