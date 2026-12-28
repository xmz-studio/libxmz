// send_msg_super.mm

#import <Foundation/Foundation.h>
#import <objc/message.h>
#import <objc/runtime.h>

#include <libxmz/objcxx-ext.hpp>

#include "../check.h"

#include <cassert>
#include <cstdio>
#include <string>

@interface xmz_test_base : NSObject
- (NSInteger)value;
- (NSInteger)add:(NSInteger)a to:(NSInteger)b;
- (NSString *)name;
@end

@implementation xmz_test_base

- (NSInteger)value
{
	return 10;
}

- (NSInteger)add:(NSInteger)a to:(NSInteger)b
{
	return a + b;
}

- (NSString *)name
{
	return @"base";
}

@end

@interface xmz_test_child : xmz_test_base
@end

@implementation xmz_test_child

- (NSInteger)value
{
	return 20;
}

- (NSInteger)add:(NSInteger)a to:(NSInteger)b
{
	return a * b;
}

- (NSString *)name
{
	return @"child";
}

@end

typedef struct {
		long a, b, c, d;
} xmz_big_struct;

@interface xmz_test_struct_base : NSObject
- (xmz_big_struct)make_big;
@end

@implementation xmz_test_struct_base

- (xmz_big_struct)make_big
{
	xmz_big_struct s = {1, 2, 3, 4};
	return s;
}

@end

@interface xmz_test_struct_child : xmz_test_struct_base
@end

@implementation xmz_test_struct_child

- (xmz_big_struct)make_big
{
	Class cur = objc_getClass("xmz_test_struct_child");
	xmz_big_struct s = xmz::objcxx::send_msg_super<xmz_big_struct>(
	    cur, self, @selector(make_big));
	s.d += 100;
	return s;
}

@end

static void test_super_int_return()
{
	xmz_test_child *c = [[xmz_test_child alloc] init];
	Class cur = objc_getClass("xmz_test_child");

	NSInteger v =
	    xmz::objcxx::send_msg_super<NSInteger>(cur, c, @selector(value));
	CHECK(v == 10, "send_msg_super returns super value");
	CHECK([c value] == 20, "direct call still dispatches to child");
	[c release];
}

static void test_super_with_args()
{
	xmz_test_child *c = [[xmz_test_child alloc] init];
	Class cur = objc_getClass("xmz_test_child");

	NSInteger r = xmz::objcxx::send_msg_super<NSInteger>(
	    cur, c, @selector(add:to:), (NSInteger)3, (NSInteger)4);
	CHECK(r == 7, "send_msg_super forwards arguments to super");
	[c release];
}

static void test_super_object_return()
{
	xmz_test_child *c = [[xmz_test_child alloc] init];
	Class cur = objc_getClass("xmz_test_child");

	id n = xmz::objcxx::send_msg_super<id>(cur, c, @selector(name));
	CHECK(n != nil, "send_msg_super object return is non-nil");
	CHECK(std::string([n UTF8String]) == "base",
	      "send_msg_super object return is super impl");
	[c release];
}

static void test_super_handle_overload()
{
	xmz_test_child *c = [[xmz_test_child alloc] init];
	Class cur = objc_getClass("xmz_test_child");

	xmz::ptr::handle h(
	    xmz::ptr::make_shared_objc<xmz::ptr::ownership::borrow>((id)c));

	NSInteger v =
	    xmz::objcxx::send_msg_super<NSInteger>(cur, h, @selector(value));
	CHECK(v == 10, "send_msg_super handle overload returns super value");

	[c release];
}

static void test_super_stret_if_needed()
{
	xmz_test_struct_child *c = [[xmz_test_struct_child alloc] init];
	Class cur = objc_getClass("xmz_test_struct_child");

	xmz_big_struct s = xmz::objcxx::send_msg_super<xmz_big_struct>(
	    cur, c, @selector(make_big));
	CHECK(s.a == 1, "stret super a");
	CHECK(s.b == 2, "stret super b");
	CHECK(s.c == 3, "stret super c");
	CHECK(s.d == 4, "stret super d");

	xmz_big_struct s2 = [c make_big];
	CHECK(s2.d == 104, "child stret adds 100 to d");

	[c release];
}

int main(void)
{
	@autoreleasepool {
		test_super_int_return();
		test_super_with_args();
		test_super_object_return();
		test_super_handle_overload();
		test_super_stret_if_needed();
	}
	if (g_fails) {
		std::fprintf(stderr, "%d check(s) failed\n", g_fails);
		return 1;
	}
	std::printf("all send_msg_super checks passed (%d passed)\n", g_passes);
	return 0;
}
