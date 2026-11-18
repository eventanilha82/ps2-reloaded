// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
extern unsigned host_errors, present_callbacks;
void set_gs_window(void* layer, unsigned width, unsigned height, float scale);
void resize_gs_window(unsigned width, unsigned height);
void release_gs_host_memory();
