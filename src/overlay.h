#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>

@interface ConePanel : NSPanel
@end
@implementation ConePanel
- (BOOL)canBecomeKeyWindow { return YES; }
@end

@interface ConeEdge : NSView
@end
@implementation ConeEdge
- (void)drawRect:(NSRect)dirty {
    (void)dirty;
    NSBezierPath* rim = [NSBezierPath bezierPathWithRoundedRect:NSInsetRect(self.bounds, 5, 5)
                                                      xRadius:17 yRadius:17];
    for (NSInteger width = 14; width >= 2; width -= 2) {
        [[NSColor colorWithSRGBRed:0.21 green:0.92 blue:0.88
                            alpha:width == 2 ? 0.42 : 0.035] setStroke];
        rim.lineWidth = width;
        [rim stroke];
    }
}
@end

@interface ConeOverlay : NSObject
@property(nonatomic, strong) ConePanel* card;
@property(nonatomic, strong) NSPanel* edge;
@property(nonatomic, strong) NSImageView* avatar;
@property(nonatomic, strong) NSTextField* status;
@property(nonatomic, strong) NSTextField* detail;
@property(nonatomic, strong) NSButton* approve;
@property(nonatomic, strong) NSButton* dismiss;
- (instancetype)initWithTarget:(id)target approve:(SEL)approve dismiss:(SEL)dismiss;
- (void)show:(NSString*)status detail:(NSString*)detail listening:(BOOL)listening approval:(BOOL)approval;
- (void)hide;
@end

@implementation ConeOverlay
- (instancetype)initWithTarget:(id)target approve:(SEL)approve dismiss:(SEL)dismiss {
    if (!(self = [super init])) return nil;
    const auto flags = NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel;
    self.card = [[ConePanel alloc] initWithContentRect:NSMakeRect(0,0,362,244) styleMask:flags
        backing:NSBackingStoreBuffered defer:NO];
    self.edge = [[NSPanel alloc] initWithContentRect:NSZeroRect styleMask:flags
        backing:NSBackingStoreBuffered defer:NO];
    for (NSPanel* panel in @[self.card, self.edge]) {
        panel.opaque = NO;
        panel.backgroundColor = NSColor.clearColor;
        panel.hasShadow = NO;
        panel.hidesOnDeactivate = NO;
        panel.collectionBehavior = NSWindowCollectionBehaviorMoveToActiveSpace |
            NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorTransient;
        panel.animationBehavior = NSWindowAnimationBehaviorNone;
    }
    self.edge.ignoresMouseEvents = YES;
    self.edge.level = NSStatusWindowLevel;
    self.card.level = NSStatusWindowLevel + 1;
    self.edge.contentView = [[ConeEdge alloc] initWithFrame:NSZeroRect];

    self.avatar = [[NSImageView alloc] initWithFrame:NSZeroRect];
    NSURL* url = [NSBundle.mainBundle URLForResource:@"cone" withExtension:@"png"];
    self.avatar.image = url ? [[NSImage alloc] initWithContentsOfURL:url] : nil;
    self.avatar.imageScaling = NSImageScaleProportionallyUpOrDown;
    self.avatar.wantsLayer = YES;

    NSVisualEffectView* bubble = [NSVisualEffectView new];
    bubble.material = NSVisualEffectMaterialHUDWindow;
    bubble.blendingMode = NSVisualEffectBlendingModeBehindWindow;
    bubble.state = NSVisualEffectStateActive;
    bubble.wantsLayer = YES;
    bubble.layer.cornerRadius = 20;
    bubble.layer.masksToBounds = YES;
    bubble.layer.borderWidth = 1;
    bubble.layer.borderColor = [NSColor colorWithWhite:1 alpha:0.12].CGColor;

    self.status = [NSTextField labelWithString:@""];
    self.status.font = [NSFont systemFontOfSize:15 weight:NSFontWeightSemibold];
    self.status.alignment = NSTextAlignmentCenter;
    self.detail = [NSTextField wrappingLabelWithString:@""];
    self.detail.alignment = NSTextAlignmentCenter;
    self.detail.font = [NSFont systemFontOfSize:12];
    self.detail.textColor = NSColor.secondaryLabelColor;
    self.detail.maximumNumberOfLines = 3;
    self.approve = [NSButton buttonWithTitle:@"Review action" target:target action:approve];
    self.dismiss = [NSButton buttonWithTitle:@"Dismiss" target:target action:dismiss];
    NSStackView* buttons = [NSStackView stackViewWithViews:@[self.dismiss, self.approve]];
    NSStackView* copy = [NSStackView stackViewWithViews:@[self.status, self.detail, buttons]];
    copy.orientation = NSUserInterfaceLayoutOrientationVertical;
    copy.alignment = NSLayoutAttributeCenterX;
    copy.spacing = 7;
    copy.translatesAutoresizingMaskIntoConstraints = NO;
    [bubble addSubview:copy];

    NSStackView* column = [NSStackView stackViewWithViews:@[self.avatar, bubble]];
    column.orientation = NSUserInterfaceLayoutOrientationVertical;
    column.alignment = NSLayoutAttributeCenterX;
    column.spacing = 8;
    column.translatesAutoresizingMaskIntoConstraints = NO;
    [self.card.contentView addSubview:column];
    [NSLayoutConstraint activateConstraints:@[
        [column.centerXAnchor constraintEqualToAnchor:self.card.contentView.centerXAnchor],
        [column.bottomAnchor constraintEqualToAnchor:self.card.contentView.bottomAnchor constant:-8],
        [self.avatar.widthAnchor constraintEqualToConstant:94],
        [self.avatar.heightAnchor constraintEqualToConstant:94],
        [bubble.widthAnchor constraintEqualToConstant:338],
        [copy.leadingAnchor constraintEqualToAnchor:bubble.leadingAnchor constant:14],
        [copy.trailingAnchor constraintEqualToAnchor:bubble.trailingAnchor constant:-14],
        [copy.topAnchor constraintEqualToAnchor:bubble.topAnchor constant:12],
        [copy.bottomAnchor constraintEqualToAnchor:bubble.bottomAnchor constant:-10],
        [self.detail.widthAnchor constraintLessThanOrEqualToAnchor:copy.widthAnchor],
        [self.status.widthAnchor constraintLessThanOrEqualToAnchor:copy.widthAnchor]
    ]];
    return self;
}

- (void)show:(NSString*)status detail:(NSString*)detail listening:(BOOL)listening approval:(BOOL)approval {
    self.status.stringValue = status;
    self.card.alphaValue = 1;
    self.detail.stringValue = detail;
    self.detail.hidden = !detail.length;
    self.approve.hidden = !approval;
    self.dismiss.title = approval ? @"Cancel" : @"Dismiss";
    self.card.ignoresMouseEvents = NO;
    NSScreen* screen = nil;
    for (NSScreen* candidate in NSScreen.screens) {
        if (NSPointInRect(NSEvent.mouseLocation, candidate.frame)) { screen = candidate; break; }
    }
    if (!screen) screen = NSScreen.mainScreen;
    NSRect frame = screen.visibleFrame;
    [self.card setFrameOrigin:NSMakePoint(NSMidX(frame)-181, NSMidY(frame)-155)];
    if (listening) {
        [self.edge setFrame:screen.frame display:YES];
        [self.edge orderFrontRegardless];
    } else [self.edge orderOut:nil];
    [self.avatar.layer removeAnimationForKey:@"pulse"];
    if (listening && !NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion) {
        CABasicAnimation* pulse = [CABasicAnimation animationWithKeyPath:@"opacity"];
        pulse.fromValue = @1.0;
        pulse.toValue = @0.64;
        pulse.autoreverses = YES;
        pulse.repeatCount = HUGE_VALF;
        pulse.duration = 0.65;
        [self.avatar.layer addAnimation:pulse forKey:@"pulse"];
    }
    [self.card orderFrontRegardless];
}
- (void)hide {
    [self.edge orderOut:nil];
    [self.card orderOut:nil];
    [self.avatar.layer removeAnimationForKey:@"pulse"];
}
@end
