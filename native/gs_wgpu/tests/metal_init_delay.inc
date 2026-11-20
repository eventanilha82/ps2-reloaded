// SPDX-License-Identifier: GPL-3.0-or-later
// Test-only fragment inside the pinned Metal initialization helper.
    fill([tmp contents]);
    // Diagnostic workload only: a true read/write dependency chain delays
    // initialization of the expansion indices on the GPU, without a CPU wait.
    constexpr NSUInteger stress_bytes=8u*1024u*1024u;
    MRCOwned<id<MTLBuffer>> stress_a=MRCTransfer([dev newBufferWithLength:stress_bytes options:MTLResourceStorageModePrivate|MTLResourceHazardTrackingModeTracked]);
    MRCOwned<id<MTLBuffer>> stress_b=MRCTransfer([dev newBufferWithLength:stress_bytes options:MTLResourceStorageModePrivate|MTLResourceHazardTrackingModeTracked]);
    MRCOwned<id<MTLFence>> stress_gate=MRCTransfer([dev newFence]);
    pxAssertRel(stress_a&&stress_b&&stress_gate,"Source-init diagnostic allocation failed");
    id<MTLBlitCommandEncoder> stress=[cb blitCommandEncoder];
    [stress setLabel:@"Own source-init dependency stress"];
    [stress fillBuffer:stress_a range:NSMakeRange(0,stress_bytes) value:0x5a];
    for(unsigned n=0;n<128;++n){
      id<MTLBuffer> from=(n&1)?stress_b:stress_a;
      id<MTLBuffer> to=(n&1)?stress_a:stress_b;
      [stress copyFromBuffer:from sourceOffset:0 toBuffer:to destinationOffset:0 size:stress_bytes];
    }
    [stress updateFence:stress_gate];[stress endEncoding];
    id<MTLBlitCommandEncoder> blit=[cb blitCommandEncoder];
    [blit waitForFence:stress_gate];
