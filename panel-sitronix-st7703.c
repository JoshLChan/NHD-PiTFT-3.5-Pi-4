#include <linux/debugfs.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/media-bus-format.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include <video/display_timing.h>
#include <video/mipi_display.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>

#define DRV_NAME "panel-sitronix-st7703"

/* Manufacturer specific Commands send via DSI */
#define ST7703_CMD_ALL_PIXEL_OFF 0x22
#define ST7703_CMD_ALL_PIXEL_ON	 0x23
#define ST7703_CMD_SETAPID	 0xB1
#define ST7703_CMD_SETDISP	 0xB2
#define ST7703_CMD_SETRGBIF	 0xB3
#define ST7703_CMD_SETCYC	 0xB4
#define ST7703_CMD_SETBGP	 0xB5
#define ST7703_CMD_SETVCOM	 0xB6
#define ST7703_CMD_SETOTP	 0xB7
#define ST7703_CMD_SETPOWER_EXT	 0xB8
#define ST7703_CMD_SETEXTC	 0xB9
#define ST7703_CMD_SETMIPI	 0xBA
#define ST7703_CMD_SETVDC	 0xBC
#define ST7703_CMD_UNKNOWN_BF 0xBF
#define ST7703_CMD_SETSCR	 0xC0
#define ST7703_CMD_SETPOWER	 0xC1
#define ST7703_CMD_SETECO	 0xC6
#define ST7703_CMD_SETIO	 0xC7
#define ST7703_CMD_SETCABC	 0xC8
#define ST7703_CMD_SETPANEL	 0xCC
#define ST7703_CMD_SETGAMMA	 0xE0
#define ST7703_CMD_SETEQ	 0xE3
#define ST7703_CMD_SETGIP1	 0xE9
#define ST7703_CMD_SETGIP2	 0xEA
#define ST7703_CMD_UNKNOWN_EF	 0xEF

struct st7703 {
	struct device *dev;
	struct drm_panel panel;
	struct gpio_desc *reset_gpio;
	struct regulator *vcc;
	struct regulator *iovcc;

	struct dentry *debugfs;
	const struct st7703_panel_desc *desc;
	enum drm_panel_orientation orientation;
};

struct st7703_panel_desc {
	const struct drm_display_mode *mode;
	unsigned int lanes;
	unsigned long mode_flags;
	enum mipi_dsi_pixel_format format;
	void (*init_sequence)(struct mipi_dsi_multi_context *dsi_ctx);
};

static inline struct st7703 *panel_to_st7703(struct drm_panel *panel)
{
	return container_of(panel, struct st7703, panel);
}


static const struct drm_display_mode NHD_35_MSXP_mode = {
    .hdisplay       = 640,
    .hsync_start    = 640 + 120,
    .hsync_end      = 640 + 120 + 120,
    .htotal         = 640 + 120 + 120 + 120,
    .vdisplay       = 480,
    .vsync_start    = 480 + 25,
    .vsync_end      = 480 + 25 + 5,
    .vtotal         = 480 + 25 + 5 + 12,
    .clock          = 31200,
    .flags          = DRM_MODE_FLAG_NHSYNC | DRM_MODE_FLAG_NVSYNC,
    .width_mm       = 56,
    .height_mm      = 78,
};




static void NHD_35_MSXP_init_sequence(struct mipi_dsi_multi_context *dsi)
{

	
	
    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETMIPI, 0x33, 0x81, 0x05, //0xBA 0x30 1 lane, 21 2 lanes
    0xF9, 0x0E, 0x0E, 0x20, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x44, 0x25, 0x00, 0x91, 0x0A,
    0x00, 0x00, 0x01, 0x4F, 0x01, 0x00, 0x00, 0x37);
	
	mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETEXTC, 0xF1, 0x12, 0x87); //0xB9 //Last is 0x87 from NH
    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETDISP, 0x78, 0x14, 0x70); //0xB2
    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETRGBIF, 0x10, 0x10, 0x28, //0xB3
    0x28, 0x03, 0xFF, 0x00, 0x00, 0x00, 0x00);

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETCYC, 0x80); //0xB4

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETBGP, 0x0A, 0x0A); //0xB5

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETVCOM, 0x70, 0x70); //0xB6

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETPOWER_EXT, 0x26);//0xB8


    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETVDC, 0x47); //0xBC

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_UNKNOWN_BF, 0x02, 0x11, 0x00); //0xBF

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETSCR, 0x73, 0x73, 0x50, 0x50, //0xC0
    0x00, 0x00, 0x12, 0x73, 0x00);

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETPOWER, 0x54, 0x00, 0x32, //0xC1
    0x32, 0x77, 0xF4, 0x77, 0x77, 0xCC, 0xCC, 0xFF,
    0xFF,0x11, 0x11,0x00,0x00,0x31);

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETIO, 0x10, 0x00, 0x0A, 0x00, //0xC7
    0x00, 0x00,0x00,0x00, 0xED, 0xC7, 0x00, 0xA5);

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETCABC, 0x10, 0x40, 0x1e, //0xC8
    0x03);

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETPANEL, 0x0B); //0xCC

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETGAMMA, 0x00, 0x05, 0x09, //0xE0
    0x29, 0x3C, 0x3F, 0x3B, 0x37, 0x05, 0x0A, 0x0C,
    0x10, 0x13, 0x10, 0x13, 0x12, 0x1A, 0x00, 0x05,
    0x09, 0x29, 0x3C, 0x3f, 0x3B, 0x37, 0x05, 0x0A,
    0x0C, 0x10, 0x13, 0x10, 0x13, 0x12, 0x1A);

    mipi_dsi_dcs_write_seq_multi(dsi, 0xE1, 0x11, 0x11, 0x91,0x00, 0x00, 0x00, 0x00 );//0xE1 , ONLY FN7703

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETEQ, 0x07, 0x07, 0x0B, 0x0B, //0xE3
    0x03, 0x0B, 0x00, 0x00, 0x00, 0x00, 0xFF, 0x04,
    0xC0, 0x10);

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETGIP1, 0x01, 0x00, 0x0E, 0x00,//0xE9
    0x00, 0xB0, 0xB1, 0x11, 0x31, 0x23, 0x28, 0x10,
    0xB0, 0xB1, 0x27, 0x08, 0x00, 0x04, 0x02, 0x00,
    0x00, 0x00, 0x00, 0x04, 0x02, 0x00, 0x00, 0x00,
    0x88, 0x88, 0xBA, 0x60, 0x24, 0x08, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x88, 0x88, 0xBA, 0x71, 0x35,
    0x18, 0x88, 0x88, 0x88, 0x88, 0x88, 0x00, 0x00,
    0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00);

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_SETGIP2, 0x97, 0x0A, 0x82, 0x02,
    0x03, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x81, 0x88, 0xBA, 0x17, 0x53, 0x88, 0x88, 0x88,
    0x88, 0x88, 0x88, 0x80, 0x88, 0xBA, 0x06, 0x42,
    0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x23, 0x00,
    0x00, 0x02, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00);

    mipi_dsi_dcs_write_seq_multi(dsi, ST7703_CMD_UNKNOWN_EF, 0xFF, 0xFF, 0x01);
mipi_dsi_msleep(dsi, 100);

}

static const struct st7703_panel_desc NHD_35_MSXP_desc = {
    .mode = &NHD_35_MSXP_mode,
    .lanes = 2,
    .mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST |
                  MIPI_DSI_MODE_NO_EOT_PACKET | MIPI_DSI_MODE_LPM,
    .format = MIPI_DSI_FMT_RGB888,
    .init_sequence = NHD_35_MSXP_init_sequence,
};

static int st7703_enable(struct drm_panel *panel)
{
	struct st7703 *ctx = panel_to_st7703(panel);
	struct mipi_dsi_device *dsi = to_mipi_dsi_device(ctx->dev);
	struct mipi_dsi_multi_context dsi_ctx = {.dsi = dsi};

	ctx->desc->init_sequence(&dsi_ctx);

	mipi_dsi_dcs_exit_sleep_mode_multi(&dsi_ctx);

	/* It takes the controller 120 msec to wake up after sleep. */
	mipi_dsi_msleep(&dsi_ctx, 120);

	mipi_dsi_dcs_set_display_on_multi(&dsi_ctx);

	if (!dsi_ctx.accum_err)
		dev_dbg(ctx->dev, "Panel init sequence done\n");

	return dsi_ctx.accum_err;
}

static int st7703_disable(struct drm_panel *panel)
{
	struct st7703 *ctx = panel_to_st7703(panel);
	struct mipi_dsi_device *dsi = to_mipi_dsi_device(ctx->dev);
	struct mipi_dsi_multi_context dsi_ctx = {.dsi = dsi};

	mipi_dsi_dcs_set_display_off_multi(&dsi_ctx);

	mipi_dsi_dcs_enter_sleep_mode_multi(&dsi_ctx);

	/* It takes the controller 120 msec to enter sleep mode. */
	mipi_dsi_msleep(&dsi_ctx, 120);

	return dsi_ctx.accum_err;
}

static int st7703_unprepare(struct drm_panel *panel)
{
	struct st7703 *ctx = panel_to_st7703(panel);

	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	regulator_disable(ctx->iovcc);
	regulator_disable(ctx->vcc);

	return 0;
}

static int st7703_prepare(struct drm_panel *panel)
{
	struct st7703 *ctx = panel_to_st7703(panel);
	int ret;

	dev_dbg(ctx->dev, "Resetting the panel\n");
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);

	ret = regulator_enable(ctx->iovcc);
	if (ret < 0) {
		dev_err(ctx->dev, "Failed to enable iovcc supply: %d\n", ret);
		return ret;
	}

	ret = regulator_enable(ctx->vcc);
	if (ret < 0) {
		dev_err(ctx->dev, "Failed to enable vcc supply: %d\n", ret);
		regulator_disable(ctx->iovcc);
		return ret;
	}

	/* Give power supplies time to stabilize before deasserting reset. */
	usleep_range(10000, 20000);

	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(15000, 20000);

	return 0;
}

static const u32 mantix_bus_formats[] = {
	MEDIA_BUS_FMT_RGB888_1X24,
};

static int st7703_get_modes(struct drm_panel *panel,
			    struct drm_connector *connector)
{
	struct st7703 *ctx = panel_to_st7703(panel);
	struct drm_display_mode *mode;

	mode = drm_mode_duplicate(connector->dev, ctx->desc->mode);
	if (!mode) {
		dev_err(ctx->dev, "Failed to add mode %ux%u@%u\n",
			ctx->desc->mode->hdisplay, ctx->desc->mode->vdisplay,
			drm_mode_vrefresh(ctx->desc->mode));
		return -ENOMEM;
	}

	drm_mode_set_name(mode);

	mode->type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED;
	connector->display_info.width_mm = mode->width_mm;
	connector->display_info.height_mm = mode->height_mm;
	drm_mode_probed_add(connector, mode);

	drm_display_info_set_bus_formats(&connector->display_info,
					 mantix_bus_formats,
					 ARRAY_SIZE(mantix_bus_formats));

	return 1;
}

static enum drm_panel_orientation st7703_get_orientation(struct drm_panel *panel)
{
	struct st7703 *st7703 = panel_to_st7703(panel);

	return st7703->orientation;
}

static const struct drm_panel_funcs st7703_drm_funcs = {
	.disable   = st7703_disable,
	.unprepare = st7703_unprepare,
	.prepare   = st7703_prepare,
	.enable	   = st7703_enable,
	.get_modes = st7703_get_modes,
	.get_orientation = st7703_get_orientation,
};

static int allpixelson_set(void *data, u64 val)
{
	struct st7703 *ctx = data;
	struct mipi_dsi_device *dsi = to_mipi_dsi_device(ctx->dev);
	struct mipi_dsi_multi_context dsi_ctx = {.dsi = dsi};

	dev_dbg(ctx->dev, "Setting all pixels on\n");
	mipi_dsi_generic_write_seq_multi(&dsi_ctx, ST7703_CMD_ALL_PIXEL_ON);
	mipi_dsi_msleep(&dsi_ctx, val * 1000);

	/*
	 * Reset the panel to get video back. NOTE: This isn't a
	 * particularly safe thing to do in general because it assumes
	 * that the screen was on to begin with, but this is just a
	 * debugfs file so it's not a huge deal.
	 */
	drm_panel_disable(&ctx->panel);
	drm_panel_unprepare(&ctx->panel);
	drm_panel_prepare(&ctx->panel);
	drm_panel_enable(&ctx->panel);

	return dsi_ctx.accum_err;
}

DEFINE_SIMPLE_ATTRIBUTE(allpixelson_fops, NULL,
			allpixelson_set, "%llu\n");

static void st7703_debugfs_init(struct st7703 *ctx)
{
	ctx->debugfs = debugfs_create_dir(DRV_NAME, NULL);

	debugfs_create_file("allpixelson", 0600, ctx->debugfs, ctx,
			    &allpixelson_fops);
}

static void st7703_debugfs_remove(struct st7703 *ctx)
{
	debugfs_remove_recursive(ctx->debugfs);
	ctx->debugfs = NULL;
}

static int st7703_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct st7703 *ctx;
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct st7703, panel,
				   &st7703_drm_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio), "Failed to get reset gpio\n");

	mipi_dsi_set_drvdata(dsi, ctx);

	ctx->dev = dev;
	ctx->desc = of_device_get_match_data(dev);

	dsi->mode_flags = ctx->desc->mode_flags;
	dsi->format = ctx->desc->format;
	dsi->lanes = ctx->desc->lanes;

	ctx->vcc = devm_regulator_get(dev, "vcc");
	if (IS_ERR(ctx->vcc))
		return dev_err_probe(dev, PTR_ERR(ctx->vcc), "Failed to request vcc regulator\n");

	ctx->iovcc = devm_regulator_get(dev, "iovcc");
	if (IS_ERR(ctx->iovcc))
		return dev_err_probe(dev, PTR_ERR(ctx->iovcc),
				     "Failed to request iovcc regulator\n");

	ret = of_drm_get_panel_orientation(dsi->dev.of_node, &ctx->orientation);
	if (ret < 0)
		return dev_err_probe(&dsi->dev, ret, "Failed to get orientation\n");

	ret = drm_panel_of_backlight(&ctx->panel);
	if (ret)
		return ret;

	drm_panel_add(&ctx->panel);

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		dev_err(dev, "mipi_dsi_attach failed (%d). Is host ready?\n", ret);
		drm_panel_remove(&ctx->panel);
		return ret;
	}

	dev_info(dev, "%ux%u@%u %ubpp dsi %udl - ready\n",
		 ctx->desc->mode->hdisplay, ctx->desc->mode->vdisplay,
		 drm_mode_vrefresh(ctx->desc->mode),
		 mipi_dsi_pixel_format_to_bpp(dsi->format), dsi->lanes);

	st7703_debugfs_init(ctx);
	return 0;
}

static void st7703_remove(struct mipi_dsi_device *dsi)
{
	struct st7703 *ctx = mipi_dsi_get_drvdata(dsi);
	int ret;

	ret = mipi_dsi_detach(dsi);
	if (ret < 0)
		dev_err(&dsi->dev, "Failed to detach from DSI host: %d\n", ret);

	drm_panel_remove(&ctx->panel);

	st7703_debugfs_remove(ctx);
}

static const struct of_device_id st7703_of_match[] = {
	{ .compatible = "forcelead,fl7703", .data = &NHD_35_MSXP_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, st7703_of_match);

static struct mipi_dsi_driver st7703_driver = {
	.probe	= st7703_probe,
	.remove = st7703_remove,
	.driver = {
		.name = DRV_NAME,
		.of_match_table = st7703_of_match,
	},
};
module_mipi_dsi_driver(st7703_driver);

MODULE_AUTHOR("Guido Günther <agx@sigxcpu.org>");
MODULE_DESCRIPTION("DRM driver for Sitronix ST7703 based MIPI DSI panels");
MODULE_LICENSE("GPL v2");
