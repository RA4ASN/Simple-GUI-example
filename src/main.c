#include <pthread.h>
#include <stdio.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sched.h>
#include <sys/time.h>
#include <sys/epoll.h>
#include <linux/fb.h>
#include <linux/kd.h>
#include <linux/gpio.h>
#include <linux/spi/spidev.h>
#include <sys/stat.h>
#include <termios.h>
#include <fcntl.h>
#include <linux/input.h>
#include <dirent.h>

#include "gui_port.h"
#include "gui.h"

#define TOUCH_EVDEV					1
#define TOUCH_EVENT_NAME			"fts_ts"
//#define TOUCH_EVENT_NAME			"wch.cn USB2IIC_CTP_CONTROL"
//#define TSC_EVDEV_RAWX 				2048
//#define TSC_EVDEV_RAWY 				2048

int sdl2_render_init(void);
void sdl2_render_update(void);
void sdl2_render_close(void);

static int stop = 0;
static uint16_t xx = 0, yy = 0, pr = 0;
int evdev_touch_fd = -1;

uint_fast16_t normalize(
	uint_fast16_t raw,
	uint_fast16_t rawmin,	// включает интервал входного raw
	uint_fast16_t rawmax,	// включает интервал входного raw
	uint_fast16_t range		// включает максимальное выходное значение
	)
{
	if (rawmin < rawmax)
	{
		// Normal direction
		const uint_fast16_t distance = rawmax - rawmin + 1;
		if (raw < rawmin)
			return 0;
		const uint_fast16_t rawoffset = raw - rawmin;
		if (rawoffset > distance)
			return range;
		return (uint_fast32_t) rawoffset * range / distance;
	}
	else
	{
		// reverse direction
		const uint_fast16_t distance = rawmin - rawmax + 1;	//
		if (raw >= rawmin)
			return 0;
		const uint_fast16_t rawoffset = rawmin - raw;
		if (rawoffset > distance)
			return range;
		return (uint_fast32_t) rawoffset * range / distance;
	}
}

static void handle_sig(int sig)
{
	printf("Waiting for process to finish... Got signal %d\n", sig);
	stop = 1;
}

static int is_event_device(const struct dirent * dir) {
	return strncmp("event", dir->d_name, 5) == 0;
}

static void check_event(int * fd, char * name, char * fname, const char * event_name)
{
	if (* fd < 0 && strstr(name, event_name)) {
		printf("Use %s for %s events\n", fname, event_name);

		* fd = open(fname, O_RDWR | O_NOCTTY | O_NDELAY);
		if (* fd == -1) {
			perror("unable open evdev interface:");
		}

		fcntl(* fd, F_SETFL, O_ASYNC | O_NONBLOCK);
	}
}

void evdev_initialize(void)
{
	struct dirent ** namelist;
	char * filename;

	int ndev = scandir("/dev/input", & namelist, is_event_device, alphasort);
	if (ndev <= 0)
		return;

	for (int i = 0; i < ndev; i++)
	{
		char fname[4096];
		int fd = -1;
		char name[256] = "???";

		snprintf(fname, sizeof(fname), "%s/%s", "/dev/input", namelist[i]->d_name);
		fd = open(fname, O_RDONLY);
		if (fd < 0)
			continue;
		ioctl(fd, EVIOCGNAME(sizeof(name)), name);

		close(fd);
		free(namelist[i]);

#if TOUCH_EVDEV
		check_event(& evdev_touch_fd, name, fname, TOUCH_EVENT_NAME);
#endif /* #if TOUCH_EVDEV */
#if ENCODER2_EVDEV
		check_event(& evdev_enc2_fd, name, fname, ENCODER2_EVENT_NAME);
#endif /* ENCODER2_EVDEV */
#if KEYBOARD_EVDEV
		check_event(& evdev_keyboard_fd, name, fname, KEYBOARD_EVENT_NAME);
#endif /* KEYBOARD_EVDEV */
#if MOUSE_EVDEV
		check_event(& evdev_mouse_fd, name, fname, MOUSE_EVENT_NAME);
#endif /* MOUSE_EVDEV */
	}

#if TOUCH_EVDEV
	if (evdev_touch_fd < 0) printf("Not found %s event devices\n", TOUCH_EVENT_NAME);
#endif /* defined (TSC1_TYPE) && TSC1_TYPE == TSC_TYPE_EVDEV */
#if ENCODER2_EVDEV
	if (evdev_enc2_fd < 0) printf("Not found %s event devices\n", ENCODER2_EVENT_NAME);
#endif /* ENCODER2_EVDEV */
#if KEYBOARD_EVDEV
	if (evdev_keyboard_fd < 0) printf("Not found %s event devices\n", KEYBOARD_EVENT_NAME);
#endif /* KEYBOARD_EVDEV */
#if MOUSE_EVDEV
	if (evdev_mouse_fd < 0) printf("Not found %s event devices\n", MOUSE_EVENT_NAME);
#endif /* MOUSE_EVDEV */
	return;
}

void get_touch_events(uint16_t * xr, uint16_t * yr)
{
	struct input_event in;

	if (evdev_touch_fd < 0) return;

	while (read(evdev_touch_fd, & in, sizeof(struct input_event)) > 0)
	{
		if(in.type == EV_ABS && (in.code == ABS_X || in.code == ABS_MT_POSITION_X))
		{
			xx = in.value;
#if defined (TSC_EVDEV_RAWX)
			xx = normalize(xx, 0, TSC_EVDEV_RAWX, 800 - 1);
#endif /* defined (TSC_EVDEV_RAWX)*/
		}
		else if (in.type == EV_ABS && (in.code == ABS_Y || in.code == ABS_MT_POSITION_Y))
		{
			yy = in.value;
#if defined (TSC_EVDEV_RAWY)
			yy = normalize(yy, 0, TSC_EVDEV_RAWY, 480 - 1);
#endif /* defined (TSC_EVDEV_RAWY) */
		}
		else if(in.type == EV_KEY && in.code == BTN_TOUCH)
			pr = in.value;
	}

	* xr = xx;
	* yr = yy;
}

uint16_t board_tsc_getxy(uint16_t * xr, uint16_t * yr)
{
	get_touch_events(xr, yr);
#if MOUSE_EVDEV
	get_mouse_events(xr, yr);
#elif SDL2_EVENTS
	pr = get_mouse_move(xr, yr);
#endif /* SDL2_EVENTS */

	return pr;
}

void main(void)
{
	signal(SIGINT, handle_sig);
	signal(SIGTERM, handle_sig);

	if (! sdl2_render_init()) return;
	evdev_initialize();
	gui_initialize();

	while(! stop)
	{
		sdl2_render_update();
		usleep(10000);
	}

	sdl2_render_close();
}
