// Simple GUI от RA4ASN

#include "gui_port_include.h"

#if WITHTOUCHGUI

#include "gui.h"
#include "framework/gui_system.h"
#include "framework/gui_structs.h"
#include "framework/gui_settings.h"
#include "framework/gui_windows.h"
#include "framework/gui_objects.h"
#include "framework/utils.h"
#include "gui_user.h"

static tf_entry_t tmpbuf[TEXT_ARRAY_SIZE];
static uint8_t tmpstr_index = 0, debug_view = 0;


void load_settings(void)
{

}

void save_settings(void)
{

}

#if WITHGUIDEBUG
void gui_add_debug(char d)
{
	static char str[TEXT_ARRAY_SIZE] = { 0 };
	static uint8_t i = 0;

	if (d == '\r')
	{
		i = 0;
		return;
	}

	if (d != '\n')
	{
		if (i < TEXT_ARRAY_SIZE)
			str[i ++ ] = d;
	}
	else
	{
		i = 0;
		if (debug_view)
			textfield_add_string("tf_debug", str, COLORPIP_WHITE);
		else
		{
			if (tmpstr_index < TEXT_ARRAY_SIZE)
			{
				memcpy(tmpbuf[tmpstr_index].text, str, TEXT_ARRAY_SIZE);
				tmpstr_index ++;
			}
		}
		memset(str, 0, ARRAY_SIZE(str));
	}
}

void gui_open_debug_window(void)
{
	debug_view = ! debug_view;
	gui_obj_set_prop("tf_debug", GUI_OBJ_VISIBLE, debug_view);
}
#endif /* WITHGUIDEBUG */

void gui_user_actions_after_close_window(void)
{

}

// *********************************************************************************************************************************************************************

/* Установки статуса основных кнопок */
/* При DISABLED в качестве необязательного параметра передать указатель на активную кнопку или NULL для блокирования всех */
void footer_buttons_state(uint_fast8_t state, ...)
{
	char name[NAME_ARRAY_SIZE];
	va_list arg;
	static uint_fast16_t bitmask_locked_buttons = 0;
	char * bt_name = NULL;

	if (state == DISABLED)
	{
		va_start(arg, state);
		bt_name = va_arg(arg, char *);
		va_end(arg);
	}

	if (state == DISABLED && bt_name)
		bitmask_locked_buttons = 0;

	for (uint8_t i = 0; i < 9; i ++)
	{
		snprintf(name, NAME_ARRAY_SIZE, "btn_main%02d", i);

		if (state == DISABLED && bt_name)
			bitmask_locked_buttons |= gui_obj_get_int_prop(name, GUI_OBJ_LOCK) << i;

		if (state == DISABLED)
		{
			uint8_t state = safe_strcmp(name, bt_name) ? DISABLED : CANCELLED;
			gui_obj_set_prop(name, GUI_OBJ_STATE, state);
			gui_obj_set_prop(name, GUI_OBJ_LOCK, state == CANCELLED ? BUTTON_LOCKED : BUTTON_NON_LOCKED);
		}
		else if (state == CANCELLED && get_parent_window() == NO_PARENT_WINDOW)
		{
			gui_obj_set_prop(name, GUI_OBJ_STATE, CANCELLED);
			gui_obj_set_prop(name, GUI_OBJ_LOCK, (bitmask_locked_buttons >> i) & 1);
		}
	}
}

void gui_main_process(void)
{
	char buf[TEXT_ARRAY_SIZE];
	const uint8_t buflen = ARRAY_SIZE(buf);
	uint8_t update = 0;
	static uint8_t freq_swipe;

	if (is_winmain_init())
	{
		update = 1;

#if WITHGUIDEBUG
		gui_obj_create("tf_debug", 70, 25, DOWN, & msgothic_11x13_mono);
		gui_obj_set_prop("tf_debug", GUI_OBJ_VISIBLE, 0);

		uint16_t w = gui_obj_get_int_prop("tf_debug", GUI_OBJ_WIDTH);
		uint16_t h = gui_obj_get_int_prop("tf_debug", GUI_OBJ_HEIGHT);
#endif /* WITHGUIDEBUG */

		gui_obj_create("btn_main00", COMMON_BUTTON_STYLE, 0, 1, "Test");
		gui_obj_create("btn_main01", COMMON_BUTTON_STYLE, 0, 0, "ASCII|demo");
		gui_obj_create("btn_main02", COMMON_BUTTON_STYLE, 0, 0, "Button 2");
		gui_obj_create("btn_main03", COMMON_BUTTON_STYLE, 0, 0, "Button 3");
		gui_obj_create("btn_main04", COMMON_BUTTON_STYLE, 0, 1, "Button 4");
		gui_obj_create("btn_main05", COMMON_BUTTON_STYLE, 0, 0, "Button 5");
		gui_obj_create("btn_main06", COMMON_BUTTON_STYLE, 0, 0, "Button 6");
		gui_obj_create("btn_main07", COMMON_BUTTON_STYLE, 0, 0, "Button 7");
		gui_obj_create("btn_main08", COMMON_BUTTON_STYLE, 0, 0, "Button 8");

#if WITHFT8
		gui_obj_set_prop("btn_main07", GUI_OBJ_TEXT, "FT8");
#endif /* WITHFT8 */
#if WITHAUDIOSAMPLESREC
		gui_obj_set_prop("btn_main06", GUI_OBJ_TEXT, "AF|samples");
#endif /* WITHAUDIOSAMPLESREC */

		char * btn0 = get_obj_name_by_idx(TYPE_BUTTON, 0);
		gui_obj_set_prop(btn0, GUI_OBJ_POS, 0, WITHGUIMAXY - common_btn_height - 1);
		gui_arrange_objects_from(btn0, 9, 9, common_btn_interval);

		load_settings();



#if WITHGUIDEBUG
		uint16_t winw = gui_get_window_draw_width();
		uint16_t winh = gui_get_window_draw_height();

		gui_obj_set_prop("tf_debug", GUI_OBJ_POS, winw / 2 - w / 2, winh / 2 - h / 2);

		for (uint8_t i = 0; i < tmpstr_index; i ++)
			textfield_add_string("tf_debug", tmpbuf[i].text, COLORPIP_WHITE);
#endif /* WITHGUIDEBUG */

		calculate_window_position(WINDOW_POSITION_FULLSCREEN);
		return;
	}

	GET_FROM_WM_QUEUE(WINDOW_MAIN)
	{
	case WM_MESSAGE_ACTION:
		if (IS_BUTTON_PRESS)	// обработка короткого нажатия кнопок
		{
			if (gui_check_obj(name, "btn_main00"))
			{
				window_t * const win = get_win(WINDOW_TEST);
				if (win->state == NON_VISIBLE)
				{
					open_window(win);
					footer_buttons_state(DISABLED, "btn_main00");
				}
				else
				{
					close_window(OPEN_PARENT_WINDOW);
					footer_buttons_state(CANCELLED);
				}
			}
			else if (gui_check_obj(name, "btn_main01"))
			{
				window_t * const win = get_win(WINDOW_3D);
				if (win->state == NON_VISIBLE)
				{
					open_window(win);
					footer_buttons_state(DISABLED, "btn_main01");
				}
				else
				{
					close_window(OPEN_PARENT_WINDOW);
					footer_buttons_state(CANCELLED);
				}
			}
		}
		else if (IS_BUTTON_LONG_PRESS)			// обработка длинного нажатия
		{
			if (gui_check_obj(name, "btn_main00"))
			{

			}
		}
		break;

	case WM_MESSAGE_UPDATE:
		update = 1;
		break;

	default:
		break;
	}

	if (update)											// обновление состояния элементов при действиях с ними, а также при запросах из базовой системы
	{

	}

#if WITHGUIDEBUG
	if (debug_view)
	{
		uint16_t x = gui_obj_get_int_prop("tf_debug", GUI_OBJ_POS_X);
		uint16_t y = gui_obj_get_int_prop("tf_debug", GUI_OBJ_POS_Y);
		uint16_t w = gui_obj_get_int_prop("tf_debug", GUI_OBJ_WIDTH);
		uint16_t h = gui_obj_get_int_prop("tf_debug", GUI_OBJ_HEIGHT);
		gui_drawrect_transparent(x - 5, y - 5, x + w + 5, y + h + 5, DEFAULT_ALPHA);
	}
#endif /* WITHGUIDEBUG */
}

void window_test_process(void)
{
	static int8_t duty = 0;

	if (is_win_init())
	{
		duty = 50; //linux_fan_pwm_set(-1);

		gui_obj_create("lbl_pwm", GUI_COLOR_YELLOW, 10);
		gui_obj_set_prop("lbl_pwm", GUI_OBJ_TEXT_FMT, "Duty: %d", duty);

		calculate_window_position(WINDOW_POSITION_AUTO);
		return;
	}

	GET_FROM_WM_QUEUE(WINDOW_TEST)
	{
		case WM_MESSAGE_ENC2_ROTATE:
			duty += action;
			if (duty < 0) duty = 0;
			if (duty > 100) duty = 100;
			//linux_fan_pwm_set(duty);

			gui_obj_set_prop("lbl_pwm", GUI_OBJ_TEXT_FMT, "Duty: %d", duty);
	}

}

/* https://www.a1k0n.net/2011/07/20/donut-math.html */
void window_ascii_demo_process(void)
{
	static float A = 0, B = 0, z[1760];
	char b[22][80];

	if (is_win_init())
	{
		gui_obj_create("tf_3d", 60, 22, UP, & msgothic_11x13_mono);

		calculate_window_position(WINDOW_POSITION_AUTO);
		return;
	}

	GET_FROM_WM_QUEUE(WINDOW_3D)
	{
	case WM_MESSAGE_CLOSE:
		return;

	default:
		break;
	}

	memset(b,' ', 80 * 22 * sizeof(char));
	memset(z, 0, 1760 * sizeof(float));
	for(float j = 0; 6.28 > j; j += 0.07)
	{
		for(float i = 0; 6.28 > i; i += 0.02)
		{
			float c = sin(i), d = cos(j), e = sin(A), f = sin(j),
					g = cos(A), h = d + 2, D = 1 / (c * h * e + f * g + 5), l = cos(i),
					m = cos(B), n = sin(B), t = c * h * g - f * e;
			int x = 30 + 30 * D * (l * h * m - t * n), y = 12 + 15 * D * (l * h * n + t * m),
					o = x + 80 * y, N = 8 * ((f * e - c * d * g) * m - c * d * e - f * g - l * d * n);
			if(22 > y && y > 0 && x > 0 && 80 > x && D > z[o])
			{
				z[o] = D;
				b[y][x] = ".,-~:;=!*#$@"[N > 0 ? N : 0];
			}
		}
	}

	gui_obj_set_prop("tf_3d", GUI_OBJ_CLEAN);
	for (int k = 0; k < 22; k ++)
		gui_obj_set_prop("tf_3d", GUI_OBJ_TEXT, b[k], GUI_COLOR_WHITE);

	A += 0.08;
	B += 0.04;
}

#if WITHSDL2VIDEO
#include "gui_port.h"

void gui_sdl2_set_renderer(void * r)
{
	__gui_set_drawbuf(r);
}

void gui_sdl2_walkthrough(void)
{
	process_gui();
}
#endif /* ! WITHSDL2VIDEO */

#endif /* WITHTOUCHGUI */
