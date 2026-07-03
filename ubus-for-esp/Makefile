include $(TOPDIR)/rules.mk

PKG_NAME:=ubus-for-esp
PKG_RELEASE:=1
PKG_VERSION:=1.0.0
PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)

include $(INCLUDE_DIR)/package.mk

define Package/ubus-for-esp
        CATEGORY:=TUYA
        TITLE:=ubus-for-esp
	DEPENDS:=+libubus +libubox +libblobmsg-json +libserialport
endef

define Build/Prepare
	rm -rf $(PKG_BUILD_DIR)
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/. $(PKG_BUILD_DIR)/
endef

define Build/Compile
	$(MAKE) -C $(PKG_BUILD_DIR) \
	CC="$(TARGET_CC)" \
	CFLAGS="$(TARGET_CFLAGS) $(TARGET_CPPFLAGS) -I$(PKG_BUILD_DIR)/includes"
	LDLIBS="-lubus -lubox -lblobmsg_json -lserialport"
endef

define Package/ubus-for-esp/description
	UBUS for ESP Source code
endef

define Package/ubus-for-esp/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/ubus-for-esp $(1)/usr/bin/ubus-for-esp
	$(INSTALL_BIN) ./files/esp-controller.init $(1)/etc/init.d/esp-controller
endef
$(eval $(call BuildPackage,ubus-for-esp))