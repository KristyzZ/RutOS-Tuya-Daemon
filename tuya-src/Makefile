include $(TOPDIR)/rules.mk

PKG_NAME:=tuya-src
PKG_RELEASE:=1
PKG_VERSION:=1.0.0
PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)

include $(INCLUDE_DIR)/package.mk


define Package/tuya-src
        CATEGORY:=TUYA
        TITLE:=tuya-src
		DEPENDS:=+tuya-sdk +libubus +libubox +libblobmsg-json +libuci
endef

define Build/Prepare
	rm -rf $(PKG_BUILD_DIR)
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/. $(PKG_BUILD_DIR)/

	mkdir -p $(PKG_BUILD_DIR)/utils
	cp $(BUILD_DIR)/tuya-sdk-1.0.0/tuya-iot-core-sdk/utils/cJSON.c $(PKG_BUILD_DIR)/utils/
	cp $(BUILD_DIR)/tuya-sdk-1.0.0/tuya-iot-core-sdk/utils/log.c $(PKG_BUILD_DIR)/utils/
endef

define Build/Compile
	$(MAKE) -C $(PKG_BUILD_DIR) \
		CC="$(TARGET_CC)" \
		CFLAGS="$(TARGET_CFLAGS) $(TARGET_CPPFLAGS) -I$(PKG_BUILD_DIR)/includes -I$(STAGING_DIR)/usr/include/tuya -I$(STAGING_DIR)/usr/include/tuya/utils -I$(STAGING_DIR)/usr/include/tuya/interface" \
		LDFLAGS="$(TARGET_LDFLAGS) -L$(STAGING_DIR)/usr/lib" \
		LDLIBS="-llink_core -largp -lutils_modules -lubus -lubox -lblobmsg_json -luci"
endef

define Package/tuya-src/description
	Tuya Daemon Source code
endef

define Package/tuya-src/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/tuya-daemon $(1)/usr/bin/tuya-daemon
	$(INSTALL_BIN) ./files/tuya_daemon.init $(1)/etc/init.d/tuya-daemon
	$(INSTALL_CONF) ./files/tuya_daemon.config $(1)/etc/config/tuya-daemon
endef

$(eval $(call BuildPackage,tuya-src))