#include <am.h>
#include <nemu.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)

void __am_gpu_init() {}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  uint32_t config = inl(VGACTL_ADDR);
  uint32_t width = config >> 16;
  uint32_t height = config & 0x0000ffff;
  *cfg = (AM_GPU_CONFIG_T){.present = true,
                           .has_accel = false,
                           .width = width,
                           .height = height,
                           .vmemsz = 0};
} // 读取正确的屏幕宽高

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  if (ctl->sync) {
    outl(SYNC_ADDR, 1);
  }
  uint32_t width = inl(VGACTL_ADDR) >> 16;
  uint32_t *fb = (uint32_t *)FB_ADDR;
  for (int y = 0; y < ctl->h; y++) {
    for (int x = 0; x < ctl->w; x++) {
      *(fb + (ctl->y + y) * width + (ctl->x + x)) =
          *((uint32_t *)ctl->pixels + y * ctl->w + x);
    }
  }
}
void __am_gpu_status(AM_GPU_STATUS_T *status) { status->ready = true; }
