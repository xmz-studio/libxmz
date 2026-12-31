/*
 * apple-ios-objc-tab.hpp
 * Created by xhzer <xhzer@outlook.com> and amzxus <amzxus@outlook.com> on 2026-12-18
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

#ifndef LIBXMZ_IOS_APPLE_OBJC_TAB_HPP
#define LIBXMZ_IOS_APPLE_OBJC_TAB_HPP
#if defined(__OBJC__) && defined(__APPLE__)
#include <functional>
#include <memory>
#include <string>
#include <vector>

#import <UIKit/UIKit.h>

#include "objc++-ext.hpp"
#include "ptr.hpp"

namespace xmz::ios::objc::tab {
	struct state {
			virtual ~state() = default;
	};

	using select_callback =
	    std::function<void(NSInteger index, std::shared_ptr<void> state)>;

	using own_callback = std::function<void(std::shared_ptr<void> state)>;

	struct item {
			UIViewController *controller = nil;
			bool wrap_in_nav = false;
			std::string title;
			std::string image;
			std::string selected_image;

			std::shared_ptr<void> state;
			own_callback on_select;
	};

	namespace _ {
		inline char k_state_box_key;
		inline char k_delegate_key;
		inline char k_dispatcher_key;

		inline void *get_ivar_ptr(id obj, const char *name)
		{
			if (!obj)
				return nullptr;
			Ivar iv = class_getInstanceVariable([obj class], name);
			if (!iv)
				return nullptr;
			auto *base = reinterpret_cast<char *>((__bridge void *)obj);
			return *reinterpret_cast<void **>(base + ivar_getOffset(iv));
		}

		inline void set_ivar_ptr(id obj, const char *name, void *value)
		{
			if (!obj)
				return;
			Ivar iv = class_getInstanceVariable([obj class], name);
			if (!iv)
				return;
			auto *base = reinterpret_cast<char *>((__bridge void *)obj);
			*reinterpret_cast<void **>(base + ivar_getOffset(iv)) = value;
		}

		struct state_box {
				std::shared_ptr<void> state;
				own_callback on_select;
		};

		inline Class make_box_class()
		{
			static Class cls = []() -> Class {
				Class existing =
				    objc_getClass("_libxmz_apple_ios_objc_tab_state_box");
				if (existing)
					return existing;
				Class c = objc_allocateClassPair(
				    [NSObject class],
				    "_libxmz_apple_ios_objc_tab_state_box",
				    0);
				class_addIvar(
				    c, "box", sizeof(void *), alignof(void *), @encode(void *));

				IMP dealloc_imp = imp_implementationWithBlock(^(id self) {
				  void *raw = get_ivar_ptr(self, "box");
				  if (raw)
					  delete static_cast<state_box *>(raw);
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

		inline id make_box_obj(state_box *box)
		{
			id obj = class_createInstance(make_box_class(), 0);
			obj = [obj init];
			set_ivar_ptr(obj, "box", box);
			return obj;
		}

		inline void attach_state(UIViewController *vc, const item &it)
		{
			if (!vc || (!it.state && !it.on_select))
				return;
			auto *box = new state_box{it.state, it.on_select};
			objc_setAssociatedObject(vc,
			                         &k_state_box_key,
			                         make_box_obj(box),
			                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);
		}

		inline state_box *get_box(UIViewController *vc)
		{
			if (!vc)
				return nullptr;
			id obj = objc_getAssociatedObject(vc, &k_state_box_key);
			if (!obj)
				return nullptr;
			return static_cast<state_box *>(get_ivar_ptr(obj, "box"));
		}

		using dispatcher = std::function<void(
		    UITabBarController *, UIViewController *, NSInteger)>;

		inline Class make_delegate_class()
		{
			static Class cls = []() -> Class {
				Class existing =
				    objc_getClass("_libxmz_apple_ios_objc_tab_delegate");
				if (existing)
					return existing;
				Class c = objc_allocateClassPair(
				    [NSObject class], "_libxmz_apple_ios_objc_tab_delegate", 0);
				class_addProtocol(c, @protocol(UITabBarControllerDelegate));

				IMP did_select = imp_implementationWithBlock(^(
				    id self, UITabBarController *tb, UIViewController *vc) {
				  id holder = objc_getAssociatedObject(tb, &k_dispatcher_key);
				  if (!holder)
					  return;
				  void *raw = get_ivar_ptr(holder, "dispatcher");
				  if (!raw)
					  return;
				  auto *d = static_cast<std::shared_ptr<dispatcher> *>(raw);
				  if (d && *d) {
					  NSInteger idx =
						  (NSInteger)[tb.viewControllers indexOfObject:vc];
					  (*d)->operator()(tb, vc, idx);
				  }
				});
				class_addMethod(c,
				                @selector
				                (tabBarController:didSelectViewController:),
				                did_select,
				                "v@:@@");

				objc_registerClassPair(c);
				return c;
			}();
			return cls;
		}

		inline id make_delegate()
		{
			return class_createInstance(make_delegate_class(), 0);
		}

		inline Class make_dispatcher_class()
		{
			static Class cls = []() -> Class {
				Class existing =
				    objc_getClass("_libxmz_apple_ios_objc_tab_dispatcher_box");
				if (existing)
					return existing;
				Class c = objc_allocateClassPair(
				    [NSObject class],
				    "_libxmz_apple_ios_objc_tab_dispatcher_box",
				    0);
				class_addIvar(c,
				              "dispatcher",
				              sizeof(void *),
				              alignof(void *),
				              @encode(void *));

				IMP dealloc_imp = imp_implementationWithBlock(^(id self) {
				  void *raw = get_ivar_ptr(self, "dispatcher");
				  if (raw)
					  delete static_cast<std::shared_ptr<dispatcher> *>(raw);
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

		inline void install_delegate(UITabBarController *tab_bar, dispatcher d)
		{
			if (!tab_bar)
				return;

			id delegate = make_delegate();
			tab_bar.delegate = (id<UITabBarControllerDelegate>)delegate;
			objc_setAssociatedObject(tab_bar,
			                         &k_delegate_key,
			                         delegate,
			                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);

			auto *box = new std::shared_ptr<dispatcher>(
			    std::make_shared<dispatcher>(std::move(d)));
			id box_obj = class_createInstance(make_dispatcher_class(), 0);
			set_ivar_ptr(box_obj, "dispatcher", box);
			objc_setAssociatedObject(tab_bar,
			                         &k_dispatcher_key,
			                         box_obj,
			                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);
		}

		inline NSUInteger find_index(NSArray<UIViewController *> *vcs,
		                             UIViewController *vc)
		{
			if (!vcs || !vc)
				return NSNotFound;

			NSUInteger idx = [vcs indexOfObject:vc];
			if (idx != NSNotFound)
				return idx;

			for (NSUInteger i = 0; i < vcs.count; ++i) {
				UIViewController *c = vcs[i];
				if ([c isKindOfClass:[UINavigationController class]] &&
				    ((UINavigationController *)c).viewControllers.firstObject ==
				        vc)
					return i;
			}
			return NSNotFound;
		}
	} /* namespace _ */

	inline UIViewController *materialize(const item &it)
	{
		UIViewController *vc = it.controller;
		if (!vc)
			return nil;

		if (!it.title.empty())
			vc.title = [NSString stringWithUTF8String:it.title.c_str()];

		UIImage *img =
		    it.image.empty()
		        ? nil
		        : [UIImage
		              imageNamed:[NSString
		                             stringWithUTF8String:it.image.c_str()]];
		UIImage *sel_img =
		    it.selected_image.empty()
		        ? nil
		        : [UIImage imageNamed:[NSString
		                                  stringWithUTF8String:it.selected_image
		                                                           .c_str()]];

		if (!vc.tabBarItem && (img || sel_img))
			vc.tabBarItem = [[UITabBarItem alloc] initWithTitle:vc.title
			                                              image:img
			                                      selectedImage:sel_img];

		_::attach_state(vc, it);

		if (it.wrap_in_nav) {
			UINavigationController *nav =
			    [[UINavigationController alloc] initWithRootViewController:vc];
			if (vc.tabBarItem)
				nav.tabBarItem = vc.tabBarItem;
			_::attach_state(nav, it);
			return nav;
		}
		return vc;
	}

	inline UITabBarController *create(const std::vector<item> &items,
	                                  NSInteger selected_index = 0,
	                                  select_callback on_select = {})
	{
		UITabBarController *tab_bar = [[UITabBarController alloc] init];
		NSMutableArray<UIViewController *> *vcs =
		    [NSMutableArray arrayWithCapacity:items.size()];
		for (const auto &it : items) {
			UIViewController *vc = materialize(it);
			if (vc)
				[vcs addObject:vc];
		}
		tab_bar.viewControllers = vcs;
		if (selected_index >= 0 && selected_index < (NSInteger)vcs.count)
			tab_bar.selectedIndex = selected_index;

		_::install_delegate(
		    tab_bar,
		    [on_select](
		        UITabBarController *tb, UIViewController *vc, NSInteger idx) {
			    auto *box = _::get_box(vc);
			    if (box && box->on_select)
				    box->on_select(box->state);
			    if (on_select)
				    on_select(idx, box ? box->state : std::shared_ptr<void>{});
		    });

		return tab_bar;
	}

	inline item make_nav(UIViewController *root,
	                     const std::string &title = "",
	                     const std::string &image = "",
	                     const std::string &selected_image = "")
	{
		item it;
		it.controller = root;
		it.wrap_in_nav = true;
		it.title = title;
		it.image = image;
		it.selected_image = selected_image;
		return it;
	}

	inline item make(UIViewController *vc,
	                 const std::string &title = "",
	                 const std::string &image = "",
	                 const std::string &selected_image = "")
	{
		item it;
		it.controller = vc;
		it.wrap_in_nav = false;
		it.title = title;
		it.image = image;
		it.selected_image = selected_image;
		return it;
	}

	inline void
	add(UITabBarController *tab_bar, const item &it, bool animated = false)
	{
		if (!tab_bar)
			return;
		UIViewController *vc = materialize(it);
		if (!vc)
			return;
		NSMutableArray<UIViewController *> *vcs =
		    [tab_bar.viewControllers mutableCopy] ?: [NSMutableArray array];
		[vcs addObject:vc];
		tab_bar.viewControllers = vcs;
		if (animated)
			tab_bar.selectedIndex = (NSInteger)vcs.count - 1;
	}

	inline void remove_at(UITabBarController *tab_bar,
	                      NSInteger index,
	                      bool animated = false)
	{
		if (!tab_bar)
			return;
		NSMutableArray<UIViewController *> *vcs =
		    [tab_bar.viewControllers mutableCopy];
		if (!vcs || index < 0 || index >= (NSInteger)vcs.count)
			return;
		[vcs removeObjectAtIndex:index];
		tab_bar.viewControllers = vcs;
		if (animated)
			tab_bar.selectedIndex =
			    MIN(tab_bar.selectedIndex, (NSInteger)vcs.count - 1);
	}

	inline void remove(UITabBarController *tab_bar,
	                   UIViewController *vc,
	                   bool animated = false)
	{
		if (!tab_bar || !vc)
			return;
		NSMutableArray<UIViewController *> *vcs =
		    [tab_bar.viewControllers mutableCopy];
		if (!vcs)
			return;
		NSUInteger idx = _::find_index(vcs, vc);
		if (idx == NSNotFound)
			return;
		[vcs removeObjectAtIndex:idx];
		tab_bar.viewControllers = vcs;
		if (animated)
			tab_bar.selectedIndex =
			    MIN(tab_bar.selectedIndex, (NSInteger)vcs.count - 1);
	}

	inline void replace(UITabBarController *tab_bar,
	                    NSInteger index,
	                    const item &it,
	                    bool animated = false)
	{
		if (!tab_bar)
			return;
		UIViewController *vc = materialize(it);
		if (!vc)
			return;
		NSMutableArray<UIViewController *> *vcs =
		    [tab_bar.viewControllers mutableCopy];
		if (!vcs || index < 0 || index >= (NSInteger)vcs.count)
			return;
		vcs[index] = vc;
		tab_bar.viewControllers = vcs;
	}

	inline void clear(UITabBarController *tab_bar)
	{
		if (!tab_bar)
			return;
		tab_bar.viewControllers = @[];
	}
} /* namespace xmz::ios::objc::tab */
#else /* !(defined(__OBJC__) && defined(__APPLE__)) */
#error "only apple platform and use objc/objc++ code, only then can it be used"
#endif /* __OBJC__ && __APPLE__ */
#endif /* LIBXMZ_IOS_APPLE_OBJC_TAB_HPP */
