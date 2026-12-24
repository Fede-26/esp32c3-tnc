#include "display.h"
#include "links.h"
#include "receiver.h"
#include "settings.h"
#include "transmitter.h"

void app_main(void)
{
    transmitter_release();
    settings_load();
    transmitter_start();
    receiver_start();
    display_start();
    links_start();
}
