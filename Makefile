TARGET      := JUNET00N_CHAT
BUILD       := build
SOURCES     := src
INCLUDES    := include

APP_NAME    := JUNET00N CHAT
APP_AUTHOR  := JUNET00N
APP_ICON    := assets/icon.png
APP_SPLASH  := assets/splash.png

LIBS        := -lwut -lcamera -lmic -lnn_fp -lnsysnet -lm

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment.")
endif

include $(DEVKITPPC)/wut_rules
