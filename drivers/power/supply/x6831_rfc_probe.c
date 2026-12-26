// SPDX-License-Identifier: GPL-2.0
/*
 * Infinix X6831: READ-ONLY test of the 33 W "rfc_ta" adapter link.
 * Reconstructed from the stock 4.19.191 kernel. It never requests a voltage
 * or current. Nothing happens until /sys/kernel/x6831_rfc/read is read.
 */
#include <linux/crc8.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/i2c.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of_gpio.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/power_supply.h>
#include <linux/sysfs.h>
#include <asm/unaligned.h>

#define RFC_REG_POWER_LIMIT	0xa4	/* le16, tenths of a watt */
#define RFC_REG_MAX_CURRENT	0xa5	/* le32, mA in the upper half */

static DEFINE_MUTEX(rfc_lock);
DECLARE_CRC8_TABLE(rfc_crc);
static struct i2c_client *rfc_client;
static struct device *sw_dev;
static struct pinctrl *sw_pinctrl;
static int gpio_scl, gpio_sda;

static int rfc_pins(const char *name)
{
	struct pinctrl_state *s = pinctrl_lookup_state(sw_pinctrl, name);

	if (IS_ERR(s))
		return PTR_ERR(s);
	return pinctrl_select_state(sw_pinctrl, s);
}

/* A plain DCP shorts D+ to D-, so SDA follows SCL. rfc_ta does not. */
static int rfc_detect_once(void)
{
	int low, high;

	gpio_direction_input(gpio_sda);
	gpio_direction_output(gpio_scl, 0);
	msleep(15);
	low = gpio_get_value(gpio_sda);
	gpio_set_value(gpio_scl, 1);
	msleep(15);
	high = gpio_get_value(gpio_sda);

	return low || !high;
}

static int rfc_detect(void)
{
	int ret;

	ret = gpio_request(gpio_sda, "rfc_sda");
	if (ret)
		return ret;
	ret = gpio_request(gpio_scl, "rfc_scl");
	if (ret)
		goto free_sda;

	ret = rfc_detect_once();
	if (!ret) {
		/* same reset pulse as stock, then one retry */
		gpio_direction_output(gpio_sda, 0);
		gpio_direction_output(gpio_scl, 0);
		msleep(20);
		gpio_direction_output(gpio_sda, 1);
		gpio_direction_output(gpio_scl, 1);
		msleep(20);
		ret = rfc_detect_once();
	}

	gpio_free(gpio_scl);
free_sda:
	gpio_free(gpio_sda);
	return ret;
}

/* Send {reg, crc8(reg)}, receive len bytes followed by their crc8 */
static int rfc_read_reg(u8 reg, u8 *val, int len)
{
	u8 tx[2], rx[8];
	int ret, tries;

	tx[0] = reg;
	tx[1] = crc8(rfc_crc, tx, 1, 0);

	for (tries = 0; tries < 2; tries++) {
		ret = i2c_master_send(rfc_client, tx, sizeof(tx));
		if (ret >= 0)
			ret = i2c_master_recv(rfc_client, rx, len + 1);
		if (ret >= 0 && crc8(rfc_crc, rx, len, 0) != rx[len])
			ret = -EBADMSG;
		if (ret >= 0) {
			memcpy(val, rx, len);
			break;
		}
		udelay(20);
	}
	usleep_range(800, 900);
	return ret < 0 ? ret : 0;
}

static bool rfc_charger_online(void)
{
	union power_supply_propval v = { 0 };
	struct power_supply *psy = power_supply_get_by_name("charger");
	int ret;

	if (!psy)
		return false;
	ret = power_supply_get_property(psy, POWER_SUPPLY_PROP_ONLINE, &v);
	power_supply_put(psy);
	return !ret && v.intval;
}

static ssize_t read_show(struct kobject *kobj, struct kobj_attribute *attr,
			 char *buf)
{
	u8 pwr[2], cur[4];
	int det, ret_pwr, ret_cur, n;

	mutex_lock(&rfc_lock);
	if (!rfc_client || !sw_pinctrl) {
		n = scnprintf(buf, PAGE_SIZE, "not ready: i2c=%d switch=%d\n",
			      !!rfc_client, !!sw_pinctrl);
		goto out;
	}
	if (!rfc_charger_online()) {
		n = scnprintf(buf, PAGE_SIZE, "no charger connected\n");
		goto out;
	}

	rfc_pins("dv2_usb_switch_gpio_high1");
	rfc_pins("dv2_usb_switch_gpio_high2");
	msleep(20);

	det = rfc_detect();
	n = scnprintf(buf, PAGE_SIZE, "detect=%d\n", det);
	if (det > 0) {
		rfc_pins("dv2_rfc_sda8");
		rfc_pins("dv2_rfc_scl8");
		msleep(50);
		ret_pwr = rfc_read_reg(RFC_REG_POWER_LIMIT, pwr, sizeof(pwr));
		ret_cur = rfc_read_reg(RFC_REG_MAX_CURRENT, cur, sizeof(cur));
		n += scnprintf(buf + n, PAGE_SIZE - n,
			       "power: ret=%d watts=%u\n", ret_pwr,
			       ret_pwr ? 0 : get_unaligned_le16(pwr) / 10);
		n += scnprintf(buf + n, PAGE_SIZE - n,
			       "current: ret=%d ma=%u\n", ret_cur,
			       ret_cur ? 0 : get_unaligned_le32(cur) >> 16);
	}

	/* give D+/D- back to USB */
	rfc_pins("dv2_usb_switch_gpio_low1");
	rfc_pins("dv2_usb_switch_gpio_low2");
out:
	mutex_unlock(&rfc_lock);
	return n;
}

static struct kobj_attribute read_attr = __ATTR(read, 0400, read_show, NULL);

static int rfc_switch_probe(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	struct pinctrl *p;

	gpio_scl = of_get_named_gpio(np, "rfc,scl8_gpio", 0);
	gpio_sda = of_get_named_gpio(np, "rfc,sda8_gpio", 0);
	if (!gpio_is_valid(gpio_scl) || !gpio_is_valid(gpio_sda))
		return -EPROBE_DEFER;

	p = devm_pinctrl_get(&pdev->dev);
	if (IS_ERR(p))
		return PTR_ERR(p);

	mutex_lock(&rfc_lock);
	sw_dev = &pdev->dev;
	sw_pinctrl = p;
	mutex_unlock(&rfc_lock);
	return 0;
}

static const struct of_device_id rfc_switch_match[] = {
	{ .compatible = "tran,usb_switch" },
	{ }
};

static struct platform_driver rfc_switch_driver = {
	.probe = rfc_switch_probe,
	.driver = {
		.name = "x6831_rfc_switch",
		.of_match_table = rfc_switch_match,
		.suppress_bind_attrs = true,
	},
};

static int rfc_i2c_probe(struct i2c_client *client,
			 const struct i2c_device_id *id)
{
	mutex_lock(&rfc_lock);
	rfc_client = client;
	mutex_unlock(&rfc_lock);
	return 0;
}

static const struct of_device_id rfc_i2c_match[] = {
	{ .compatible = "richtek,rfc_ta" },
	{ }
};

static const struct i2c_device_id rfc_i2c_id[] = {
	{ "rfc_ta", 0 },
	{ }
};

static struct i2c_driver rfc_i2c_driver = {
	.probe = rfc_i2c_probe,
	.id_table = rfc_i2c_id,
	.driver = {
		.name = "x6831_rfc_ta",
		.of_match_table = rfc_i2c_match,
		.suppress_bind_attrs = true,
	},
};

static int __init x6831_rfc_init(void)
{
	struct kobject *kobj;
	int ret;

	crc8_populate_msb(rfc_crc, 0x07);
	ret = platform_driver_register(&rfc_switch_driver);
	if (ret)
		return ret;
	ret = i2c_add_driver(&rfc_i2c_driver);
	if (ret)
		goto unreg;

	kobj = kobject_create_and_add("x6831_rfc", kernel_kobj);
	if (!kobj || sysfs_create_file(kobj, &read_attr.attr)) {
		kobject_put(kobj);
		i2c_del_driver(&rfc_i2c_driver);
		ret = -ENOMEM;
		goto unreg;
	}
	return 0;
unreg:
	platform_driver_unregister(&rfc_switch_driver);
	return ret;
}
late_initcall(x6831_rfc_init);
