#include <common_2.h>

static Context *do_event(Event e, Context *c) {
  switch (e.event) {
  case EVENT_YIELD:
    printf("Yield event received in IRQ handler.\n");
    break;
  default:
    // panic("Unhandled event ID = %d", e.event);
    printf("Unhandled event ID = %d\n", e.event);
    break;
  }
  return c;
}

void init_irq(void) {
  Log("Initializing interrupt/exception handler...");
  cte_init(do_event);
}
