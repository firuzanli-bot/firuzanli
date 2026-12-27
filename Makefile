NAME = MaqamTune
FILES_DSP = Plugin.cpp
FILES_UI = UI.cpp
UI_TYPE = opengl
DPF_PATH = ../DPF
include $(DPF_PATH)/Makefile.plugins.mk
TARGETS = vst3
all: $(TARGETS)
