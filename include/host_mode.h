/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>

/* true si el equipo conectado ahora (USB o perfil Bluetooth) esta marcado como Mac */
bool host_mode_is_mac(void);
void host_mode_set_mac(bool mac);
