local ConfigService = require("api/ConfigService")

local Tuya = ConfigService:new({
    create = true,
    delete = true
})

local TuyaConfig = Tuya:section(
    "tuya-daemon",
    "tuya_daemon"
)

TuyaConfig:option("enable")
TuyaConfig:option("product_id")
TuyaConfig:option("device_id")
TuyaConfig:option("device_secret")

return Tuya