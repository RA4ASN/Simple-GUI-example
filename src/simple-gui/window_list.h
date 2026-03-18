#ifndef X
	#error PLEASE, DO NOT USE THIS FILE DIRECTLY
#endif

#define WINDOW_LIST(X) 																									\
    X(MAIN,              DUMMY,    	    ALIGN_LEFT_X,   "",                          0, gui_main_process) 				\
	X(3D,                DUMMY,         ALIGN_CENTER_X, "ASCII demo",                1, window_ascii_demo_process)		\
    X(TEST,              DUMMY,         ALIGN_CENTER_X, "Test window",               1, window_test_process)
