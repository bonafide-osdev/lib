// SPDX-FileCopyrightText: 2026 Scott Parlane
// SPDX-License-Identifier: LGPL-3.0-only

#ifndef _EXTRA_DMA_H
#define _EXTRA_DMA_H

#include "sys/types.h"

// Get memory that a (PCI) device can use too: it's all together, below 256 MB, and starts at a
// multiple of 64 KB. It's full of 0s. physical is where the device finds it. NULL: there isn't any
void *dma_alloc(size_t size, u32 *physical);

#endif
