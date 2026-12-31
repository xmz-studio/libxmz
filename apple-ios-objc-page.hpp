/*
 * apple-ios-objc-page.hpp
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

#ifndef LIBXMZ_IOS_APPLE_OBJC_PAGE_HPP
#define LIBXMZ_IOS_APPLE_OBJC_PAGE_HPP
#if defined(__OBJC__) && defined(__APPLE__)
#include <Block.h>
#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>

#include "apple-ios-objc.hpp"
#include "objcxx-ext.hpp"

namespace xmz::ios::objc::page {
	namespace _ {
		inline char k_handler_key;

		inline Class make_handler_class()
		{
			static Class cls = []() -> Class {
				Class existing =
				    objc_getClass("_libxmz_apple_ios_objc_page_handler");
				if (existing)
					return existing;
				Class c = objc_allocateClassPair(
				    [NSObject class], "_libxmz_apple_ios_objc_page_handler", 0);
				class_addIvar(c,
				              "block",
				              sizeof(void *),
				              alignof(void *),
				              @encode(void *));

				IMP invoke = imp_implementationWithBlock(^(id self, id sender) {
				  Ivar iv = class_getInstanceVariable([self class], "block");
				  if (!iv)
					  return;
				  auto *base = reinterpret_cast<char *>((__bridge void *)self);
				  void *raw =
					  *reinterpret_cast<void **>(base + ivar_getOffset(iv));
				  if (raw) {
					  auto *fn = static_cast<void (^)(void)>(raw);
					  if (fn)
						  fn();
				  }
				});
				class_addMethod(c, sel_registerName("invoke:"), invoke, "v@:@");

				IMP dealloc_imp = imp_implementationWithBlock(^(id self) {
				  Ivar iv = class_getInstanceVariable([self class], "block");
				  if (iv) {
					  auto *base =
						  reinterpret_cast<char *>((__bridge void *)self);
					  void *raw =
						  *reinterpret_cast<void **>(base + ivar_getOffset(iv));
					  if (raw) {
						  Block_release(raw);
						  *reinterpret_cast<void **>(
							  base + ivar_getOffset(iv)) = nullptr;
					  }
				  }
				  xmz::objcxx::send_msg_super<void>(
					  object_getClass(self), self, sel_registerName("dealloc"));
				});
				class_addMethod(
				    c, sel_registerName("dealloc"), dealloc_imp, "v@:");

				objc_registerClassPair(c);
				return c;
			}();
			return cls;
		}

		inline id make_handler(void (^block)(void))
		{
			id obj = class_createInstance(make_handler_class(), 0);
			obj = [obj init];
			Ivar iv = class_getInstanceVariable([obj class], "block");
			if (iv) {
				auto *base = reinterpret_cast<char *>((__bridge void *)obj);
				void *copied = Block_copy((__bridge void *)block);
				*reinterpret_cast<void **>(base + ivar_getOffset(iv)) = copied;
			}
			return obj;
		}
	} /* namespace _ */

	inline void setup(UIViewController *vc, UIView *rootView)
	{
		if (!vc || !rootView)
			return;
		vc.view = rootView;
		rootView.translatesAutoresizingMaskIntoConstraints = NO;
	}

	inline void on_tap(UIButton *btn, void (^handler)(void))
	{
		if (!btn || !handler)
			return;
		if (@available(iOS 14.0, *)) {
			UIAction *action = [UIAction
			    actionWithHandler:^(__kindof UIAction *a) { handler(); }];
			[btn addAction:action forControlEvents:UIControlEventTouchUpInside];
		} else {
			id holder = _::make_handler(handler);
			[btn addTarget:holder
			              action:sel_registerName("invoke:")
			    forControlEvents:UIControlEventTouchUpInside];
			objc_setAssociatedObject(btn,
			                         &_::k_handler_key,
			                         holder,
			                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);
		}
	}

	inline void on_change(UITextField *tf, void (^handler)(void))
	{
		if (!tf || !handler)
			return;
		if (@available(iOS 14.0, *)) {
			UIAction *action = [UIAction
			    actionWithHandler:^(__kindof UIAction *a) { handler(); }];
			[tf addAction:action forControlEvents:UIControlEventEditingChanged];
		} else {
			id holder = _::make_handler(handler);
			[tf addTarget:holder
			              action:sel_registerName("invoke:")
			    forControlEvents:UIControlEventEditingChanged];
			objc_setAssociatedObject(tf,
			                         &_::k_handler_key,
			                         holder,
			                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);
		}
	}

	inline void on_change(UISwitch *sw, void (^handler)(void))
	{
		if (!sw || !handler)
			return;
		if (@available(iOS 14.0, *)) {
			UIAction *action = [UIAction
			    actionWithHandler:^(__kindof UIAction *a) { handler(); }];
			[sw addAction:action forControlEvents:UIControlEventValueChanged];
		} else {
			id holder = _::make_handler(handler);
			[sw addTarget:holder
			              action:sel_registerName("invoke:")
			    forControlEvents:UIControlEventValueChanged];
			objc_setAssociatedObject(sw,
			                         &_::k_handler_key,
			                         holder,
			                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);
		}
	}

	inline void fill(UIView *view, UIView *inView)
	{
		if (!view || !inView)
			return;
		view.translatesAutoresizingMaskIntoConstraints = NO;
		[NSLayoutConstraint activateConstraints:@[
			[view.topAnchor
			    constraintEqualToAnchor:inView.safeAreaLayoutGuide.topAnchor],
			[view.bottomAnchor
			    constraintEqualToAnchor:inView.safeAreaLayoutGuide
			                                .bottomAnchor],
			[view.leadingAnchor
			    constraintEqualToAnchor:inView.safeAreaLayoutGuide
			                                .leadingAnchor],
			[view.trailingAnchor
			    constraintEqualToAnchor:inView.safeAreaLayoutGuide
			                                .trailingAnchor]
		]];
	}

	inline void fill(UIView *view, UIView *inView, CGFloat padding)
	{
		if (!view || !inView)
			return;
		view.translatesAutoresizingMaskIntoConstraints = NO;
		[NSLayoutConstraint activateConstraints:@[
			[view.topAnchor
			    constraintEqualToAnchor:inView.safeAreaLayoutGuide.topAnchor
			                   constant:padding],
			[view.bottomAnchor
			    constraintEqualToAnchor:inView.safeAreaLayoutGuide.bottomAnchor
			                   constant:-padding],
			[view.leadingAnchor
			    constraintEqualToAnchor:inView.safeAreaLayoutGuide.leadingAnchor
			                   constant:padding],
			[view.trailingAnchor
			    constraintEqualToAnchor:inView.safeAreaLayoutGuide
			                                .trailingAnchor
			                   constant:-padding]
		]];
	}
} /* namespace xmz::ios::objc::page */
#else
#error "only apple platform and use objc/objc++ code, only then can it be used"
#endif /* __OBJC__ && __APPLE__ */
#endif /* LIBXMZ_IOS_APPLE_OBJC_PAGE_HPP */
