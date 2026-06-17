include $(TOPDIR)/rules.mk

PKG_NAME:=tuya-sdk
PKG_RELEASE:=1
PKG_VERSION:=1.0.0
PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL:=https://github.com/tuya/tuya-iot-core-sdk
PKG_SOURCE_VERSION:=0208badefb2003d30e70b5b875395e3187c850d9
PKG_MIRROR_HASH:=skip
PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)/tuya-iot-core-sdk

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/cmake.mk

define Package/tuya-sdk
        CATEGORY:=TUYA
        TITLE:=tuya-sdk
endef

define Package/tuya-sdk/description
	Tuya SDK for connecting to Developer platform
endef

define Build/Install
	:
endef

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/lib $(1)/usr/include
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/lib/lib*.so* $(1)/usr/lib/
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/include/* $(1)/usr/include/
	$(INSTALL_DIR) $(1)/usr/include/tuya/utils
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/utils/*.h* $(1)/usr/include/tuya/utils/
	$(INSTALL_DIR) $(1)/usr/include/tuya/interface
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/interface/*.h* $(1)/usr/include/tuya/interface/
	$(INSTALL_DIR) $(1)/usr/include/tuya/middleware
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/middleware/*.h* $(1)/usr/include/tuya/middleware/
endef

define Package/tuya-sdk/install
		$(INSTALL_DIR) $(1)/usr/lib
		$(INSTALL_BIN) $(PKG_BUILD_DIR)/lib/lib*.so* $(1)/usr/lib/
endef

$(eval $(call BuildPackage,tuya-sdk))