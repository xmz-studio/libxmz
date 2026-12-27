/*
 * ptr.hpp
 * Created by XMZ Studio and xhzer <xhzer@outlook.com> and amzxus <amzxus@outlook.com> on 2026-12-17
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

#ifndef LIBXMZ_PTR_HPP
#define LIBXMZ_PTR_HPP
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>
#include <variant>
#ifdef __OBJC__
#import <CoreFoundation/CoreFoundation.h>
#import <objc/objc.h>
#import <objc/runtime.h>
extern "C" void objc_release(id);
#define LIBXMZ_OBJC_PTR_HAS_RUNTIME 1
#if __has_feature(objc_arc)
#define LIBXMZ_OBJC_PTR_ARC 1
#else /* !__has_feature(objc_arc) */
#define LIBXMZ_OBJC_PTR_ARC 0
#endif /* __has_feature(objc_arc) */
#else  /* !__OBJC__ */
#define LIBXMZ_OBJC_PTR_HAS_RUNTIME 0
#define LIBXMZ_OBJC_PTR_ARC 0
#endif /* __OBJC__ */

namespace xmz::ptr {
#ifdef __OBJC__
	using id_t = id;
	using cf_t = CFTypeRef;
#else  /* !__OBJC__ */
	struct objc_object;
	using id_t = objc_object *;
	using cf_t = const void *;
#endif /* __OBJC__ */

	enum class ownership {
		borrow, /* don't have, don't release */
		retain, /* take over after +1 (need to hold the original citation) */
		adopt   /* direct takeover has +1 */
	};

	struct adopted_raw {
			void *p;

			explicit adopted_raw(void *p) noexcept
			    : p(p)
			{}
	};

#if LIBXMZ_OBJC_PTR_HAS_RUNTIME
	inline void release_objc(void *p) noexcept
	{
		if (!p)
			return;
#if LIBXMZ_OBJC_PTR_ARC
		objc_release((__bridge id)p);
#else  /* !LIBXMZ_OBJC_PTR_ARC */
		[(id)p release];
#endif /* LIBXMZ_OBJC_PTR_ARC */
	}

	inline void release_cf(void *p) noexcept
	{
		if (p)
			CFRelease(p);
	}

	inline void *retain_objc(id_t p) noexcept
	{
		if (!p)
			return nullptr;
#if LIBXMZ_OBJC_PTR_ARC
		return (__bridge_retained void *)p;
#else  /* !LIBXMZ_OBJC_PTR_ARC */
		return (void *)[(id)p retain];
#endif /* LIBXMZ_OBJC_PTR_ARC */
	}

	inline void *retain_cf(cf_t p) noexcept
	{
		if (!p)
			return nullptr;
		CFRetain(p);
		return const_cast<void *>(p);
	}

	inline void *adopt_from_arc(id_t p) noexcept
	{
		if (!p)
			return nullptr;
#if LIBXMZ_OBJC_PTR_ARC
		return (__bridge_retained void *)p;
#else  /* !LIBXMZ_OBJC_PTR_ARC */
		return (void *)p;
#endif /* LIBXMZ_OBJC_PTR_ARC */
	}
#else  /* !LIBXMZ_OBJC_PTR_HAS_RUNTIME */
	inline void release_objc(void *) noexcept
	{}

	inline void release_cf(void *) noexcept
	{}

	inline void *retain_objc(id_t) noexcept
	{
		return nullptr;
	}

	inline void *retain_cf(cf_t) noexcept
	{
		return nullptr;
	}

	inline void *adopt_from_arc(id_t) noexcept
	{
		return nullptr;
	}
#endif /* LIBXMZ_OBJC_PTR_HAS_RUNTIME */
	struct deleter {
			enum class kind : std::uint8_t {
				none,
				objc,
				cf,
				cpp
			};
			kind k = kind::none;
			void (*fn)(void *) noexcept = nullptr;

			deleter() = default;

			explicit deleter(kind kk) noexcept
			    : k(kk)
			{}

			deleter(kind kk, void (*f)(void *) noexcept) noexcept
			    : k(kk),
			      fn(f)
			{}

			void operator()(void *p) const noexcept
			{
				if (!p)
					return;
				switch (k) {
				case kind::objc:
					release_objc(p);
					break;
				case kind::cf:
					release_cf(p);
					break;
				case kind::cpp:
					if (fn)
						fn(p);
					break;
				case kind::none:
					break;
				}
			}
	};

	template <class T> using shared_ref = std::shared_ptr<T>;
	template <class T> using unique_ref = std::unique_ptr<T, deleter>;

	inline void *acquire_objc(id_t p, ownership o) noexcept
	{
		if (!p)
			return nullptr;
		switch (o) {
		case ownership::borrow:
#if LIBXMZ_OBJC_PTR_ARC
			return (__bridge void *)p;
#else  /* !LIBXMZ_OBJC_PTR_ARC */
			return (void *)p;
#endif /* LIBXMZ_OBJC_PTR_ARC */
		case ownership::retain:
			return retain_objc(p);
		case ownership::adopt:
			return adopt_from_arc(p);
		}
		return nullptr;
	}

	inline void *acquire_cf(cf_t p, ownership o) noexcept
	{
		if (!p)
			return nullptr;
		switch (o) {
		case ownership::borrow:
			return const_cast<void *>(p);
		case ownership::retain:
			return retain_cf(p);
		case ownership::adopt:
			return const_cast<void *>(p);
		}
		return nullptr;
	}

	inline deleter make_deleter(ownership o, bool is_cf) noexcept
	{
		if (o == ownership::borrow)
			return deleter{deleter::kind::none};
		return deleter{is_cf ? deleter::kind::cf : deleter::kind::objc};
	}

	template <ownership O>
	inline shared_ref<void> make_shared_objc(id_t p) noexcept
	{
		void *raw = acquire_objc(p, O);
		return shared_ref<void>(raw, make_deleter(O, false));
	}

	template <ownership O>
	inline unique_ref<void> make_unique_objc(id_t p) noexcept
	{
		void *raw = acquire_objc(p, O);
		return unique_ref<void>(raw, make_deleter(O, false));
	}

	template <ownership O>
	inline shared_ref<void> make_shared_objc_raw(void *p) noexcept
	{
#if LIBXMZ_OBJC_PTR_ARC
		static_assert(
		    O != ownership::adopt,
		    "xmz::ptr::shared_ref->ARC: adopt on raw void* is unsafe; "
		    "use xmz::ptr::make_shared_objc_adopted_raw(adopted_raw{p})");
#endif
		return shared_ref<void>(p, make_deleter(O, false));
	}

	template <ownership O>
	inline unique_ref<void> make_unique_objc_raw(void *p) noexcept
	{
#if LIBXMZ_OBJC_PTR_ARC
		static_assert(
		    O != ownership::adopt,
		    "xmz::ptr::unique_ref->ARC: adopt on raw void* is unsafe; "
		    "use xmz::ptr::make_unique_objc_adopted_raw(adopted_raw{p})");
#endif
		return unique_ref<void>(p, make_deleter(O, false));
	}

	inline shared_ref<void> make_shared_objc_adopted_raw(adopted_raw r) noexcept
	{
		return shared_ref<void>(r.p, make_deleter(ownership::adopt, false));
	}

	inline unique_ref<void> make_unique_objc_adopted_raw(adopted_raw r) noexcept
	{
		return unique_ref<void>(r.p, make_deleter(ownership::adopt, false));
	}

	template <ownership O>
	inline shared_ref<void> make_shared_cf(cf_t p) noexcept
	{
		void *raw = acquire_cf(p, O);
		return shared_ref<void>(raw, make_deleter(O, true));
	}

	template <ownership O>
	inline unique_ref<void> make_unique_cf(cf_t p) noexcept
	{
		void *raw = acquire_cf(p, O);
		return unique_ref<void>(raw, make_deleter(O, true));
	}

	template <class T, class D = std::default_delete<T>>
	inline shared_ref<T> make_shared_cpp(T *p, D d = {}) noexcept
	{
		return shared_ref<T>(p, std::move(d));
	}

	template <class T> inline unique_ref<T> make_unique_cpp(T *p) noexcept
	{
		auto fn = +[](void *q) noexcept { delete static_cast<T *>(q); };
		return unique_ref<T>(p, deleter{deleter::kind::cpp, fn});
	}

	template <class T>
	inline shared_ref<void> make_shared_cpp_erased(T *p) noexcept
	{
		auto fn = +[](void *q) noexcept { delete static_cast<T *>(q); };
		return shared_ref<void>(p, deleter{deleter::kind::cpp, fn});
	}

	class handle {
		public:
			handle() = default;

			explicit handle(shared_ref<void> r) noexcept
			    : ptr_(r.get()),
			      holder_(std::move(r))
			{}

			explicit handle(unique_ref<void> r) noexcept
			    : ptr_(r.get()),
			      holder_(shared_ref<void>(r.release(), r.get_deleter()))
			{}

			template <class T>
			explicit handle(shared_ref<T> r) noexcept
			    : ptr_(r.get()),
			      holder_(alias_void(std::move(r)))
			{}

			void *get() const noexcept
			{
				return ptr_;
			}

			explicit operator bool() const noexcept
			{
				return ptr_ != nullptr;
			}

			template <class T> T *as() const noexcept
			{
				return static_cast<T *>(ptr_);
			}
		private:
			void *ptr_ = nullptr;
			shared_ref<void> holder_;

			template <class T>
			static shared_ref<void> alias_void(shared_ref<T> r) noexcept
			{
				return shared_ref<void>(r, r.get());
			}
	};

	template <class T>
	inline handle make_handle_shared(shared_ref<T> r) noexcept
	{
		return handle(std::move(r));
	}

	struct handle_info {
			std::string_view name;
			ownership own;
			std::optional<std::uintptr_t> addr;
	};

	inline handle_info
	describe(const handle &h, std::string_view name, ownership o) noexcept
	{
		return handle_info{name,
		                   o,
		                   h.get()
		                       ? std::optional<std::uintptr_t>(
		                             reinterpret_cast<std::uintptr_t>(h.get()))
		                       : std::nullopt};
	}

#if LIBXMZ_OBJC_PTR_HAS_RUNTIME
	inline id_t take_to_arc(unique_ref<void> &u) noexcept
	{
		if (!u)
			return nil;
		void *raw = u.release();
#if LIBXMZ_OBJC_PTR_ARC
		return (__bridge_transfer id_t)raw;
#else  /* !LIBXMZ_OBJC_PTR_ARC */
		return (id_t)raw;
#endif /* LIBXMZ_OBJC_PTR_ARC */
	}

	inline id_t retain_to_arc(void *raw) noexcept
	{
		if (!raw)
			return nil;
#if LIBXMZ_OBJC_PTR_ARC
		void *plus1 = retain_objc((__bridge id_t)raw);
		return (__bridge_transfer id_t)plus1;
#else  /* !LIBXMZ_OBJC_PTR_ARC */
		void *plus1 = retain_objc((id_t)raw);
		return (id_t)plus1;
#endif /* LIBXMZ_OBJC_PTR_ARC */
	}
#endif /* LIBXMZ_OBJC_PTR_HAS_RUNTIME */
} /* namespace xmz::ptr */
#endif /* LIBXMZ_PTR_HPP */
