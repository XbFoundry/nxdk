# SPDX-License-Identifier: MIT

XBE_TITLE = XBDK\ MCP
GEN_XISO = $(XBE_TITLE).iso
SRCS = $(CURDIR)/main.cpp $(CURDIR)/files.cpp $(CURDIR)/http.cpp
NXDK_DIR ?= $(CURDIR)/../..
NXDK_PACKAGES = cxxmcp lwip
NXDK_CXXFLAGS += -std=c++17

include $(NXDK_DIR)/Makefile
