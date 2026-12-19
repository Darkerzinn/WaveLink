THEOS ?= /home/ubuntu/theos
TARGET := iphone:clang:16.5:9.0
ARCHS = armv7
SDKVERSION = 16.5
THEOS_PLATFORM_DEB_COMPRESSION_TYPE = gzip
TARGET_PRIVATE_FRAMEWORK_PATH = $(THEOS)/sdks/iPhoneOS16.5.sdk/System/Library/Frameworks

include $(THEOS)/makefiles/common.mk

APPLICATION_NAME = WaveLink
WaveLink_FILES = main.m WaveLinkAppDelegate.m WaveLinkViewController.m WaveLinkSettingsViewController.m
WaveLink_FRAMEWORKS = UIKit AudioToolbox AVFoundation
WaveLink_CFLAGS = -fobjc-arc -fblocks -Wall -Wextra -F$(SYSROOT)/System/Library/Frameworks
WaveLink_LDFLAGS = -F$(SYSROOT)/System/Library/Frameworks
WaveLink_RESOURCE_FILES = Info.plist Resources/Icon.png Resources/Icon@2x.png Resources/Icon-60@2x.png Resources/Icon-60@3x.png Resources/Icon-40@2x.png Resources/Icon-29@2x.png Resources/Icon-76@2x.png
WaveLink_INSTALL_PATH = /Applications

include $(THEOS_MAKE_PATH)/application.mk

after-stage::
	@python3 -c 'import plistlib,sys; p=sys.argv[1]; f=open(p,"rb"); d=plistlib.load(f); f.close(); d["MinimumOSVersion"]="9.0"; d.pop("LSMinimumSystemVersion", None); f=open(p,"wb"); plistlib.dump(d,f,fmt=plistlib.FMT_XML); f.close()' "$(THEOS_STAGING_DIR)/Applications/WaveLink.app/Info.plist"
	@chmod 644 "$(THEOS_STAGING_DIR)/Applications/WaveLink.app/Info.plist"
