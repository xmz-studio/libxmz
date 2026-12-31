// TabTest.mm
#import <libxmz/apple-ios-objc-tab.hpp>
#import <UIKit/UIKit.h>

struct counter_state : xmz::ios::objc::tab::state {
		int count = 0;
		std::string name;

		counter_state(std::string n)
		    : name(std::move(n))
		{}
};

namespace tab = xmz::ios::objc::tab;

@interface RootViewController : UIViewController
@end

@implementation RootViewController

- (void)viewDidLoad
{
	[super viewDidLoad];
	self.view.backgroundColor = UIColor.systemBackgroundColor;

	UIViewController *home = [[UIViewController alloc] init];
	home.view.backgroundColor = UIColor.systemRedColor;
	home.title = @"Home";

	UIViewController *discover = [[UIViewController alloc] init];
	discover.view.backgroundColor = UIColor.systemGreenColor;
	discover.title = @"Discover";

	UIViewController *profile = [[UIViewController alloc] init];
	profile.view.backgroundColor = UIColor.systemBlueColor;
	profile.title = @"Profile";

	auto make_home = [&]() {
		auto it = tab::make_nav(home, "Home");
		auto st = std::make_shared<counter_state>("home");
		it.state = st;
		it.on_select = [](std::shared_ptr<void> s) {
			auto c = std::static_pointer_cast<counter_state>(s);
			c->count++;
			NSLog(@"[home] count = %d", c->count);
		};
		return it;
	};

	auto make_discover = [&]() {
		auto it = tab::make_nav(discover, "Discover");
		auto st = std::make_shared<counter_state>("discover");
		it.state = st;
		it.on_select = [](std::shared_ptr<void> s) {
			auto c = std::static_pointer_cast<counter_state>(s);
			c->count++;
			NSLog(@"[discover] count = %d", c->count);
		};
		return it;
	};

	auto make_profile = [&]() {
		auto it = tab::make(profile, "Profile");
		auto st = std::make_shared<counter_state>("profile");
		it.state = st;
		it.on_select = [](std::shared_ptr<void> s) {
			auto c = std::static_pointer_cast<counter_state>(s);
			c->count++;
			NSLog(@"[profile] count = %d", c->count);
		};
		return it;
	};

	std::vector<tab::item> items = {
	    make_home(),
	    make_discover(),
	    make_profile(),
	};

	UITabBarController *tab_bar =
	    tab::create(items, 0, [](NSInteger idx, std::shared_ptr<void> state) {
		    auto c = std::static_pointer_cast<counter_state>(state);
		    NSLog(@"[global] selected tab %ld, state=%s (count=%d)",
		          (long)idx,
		          c ? c->name.c_str() : "<null>",
		          c ? c->count : -1);
	    });

	[self addChildViewController:tab_bar];
	tab_bar.view.frame = self.view.bounds;
	tab_bar.view.autoresizingMask =
	    UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
	[self.view addSubview:tab_bar.view];
	[tab_bar didMoveToParentViewController:self];

	__weak UITabBarController *weak_tab = tab_bar;
	dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC),
	               dispatch_get_main_queue(),
	               ^{
		               UIViewController *settings =
		                   [[UIViewController alloc] init];
		               settings.view.backgroundColor =
		                   UIColor.systemOrangeColor;
		               auto it = tab::make_nav(settings, "Setting");
		               auto st = std::make_shared<counter_state>("settings");
		               it.state = st;
		               it.on_select = [](std::shared_ptr<void> s) {
			               auto c = std::static_pointer_cast<counter_state>(s);
			               c->count++;
			               NSLog(@"[settings] count = %d", c->count);
		               };
		               tab::add(weak_tab, it, true);
	               });

	dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 6 * NSEC_PER_SEC),
	               dispatch_get_main_queue(),
	               ^{ tab::remove_at(weak_tab, 1, true); });
}

@end
