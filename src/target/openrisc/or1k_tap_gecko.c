// SPDX-License-Identifier: GPL-2.0-or-later

/***************************************************************************
 *   Copyright (C) 2013 by Franck Jullien                                  *
 *   elec4fun@gmail.com                                                    *
 ***************************************************************************/

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "or1k_tap.h"
#include "or1k.h"

#include <jtag/jtag.h>

// arbitrarily using custom instruction 0x32 to communicate with debug controler 
#define OR1K_TAP_INST_DEBUG	0x32
#define OR1K_TAP_INST_IDCODE	0b11100000

static int test_get_id_code(struct or1k_jtag *jtag_info) {

	LOG_DEBUG("---------------");

	struct jtag_tap *tap = jtag_info->tap;
	struct scan_field field;
	uint8_t ir_value = OR1K_TAP_INST_DEBUG;
	
	LOG_DEBUG("moving gecko tap IR to IDCODE");

	ir_value = OR1K_TAP_INST_IDCODE;

	field.num_bits = tap->ir_length;
	field.out_value = &ir_value;
	field.in_value = NULL;

	jtag_add_ir_scan(tap, &field, TAP_IDLE);
	jtag_execute_queue();

	//////////////

	LOG_DEBUG("reading IDCODE from gecko tap dr");

	uint8_t *idcode_buffer = calloc(4, 2);
	if (!idcode_buffer)
		return ERROR_JTAG_INIT_FAILED;

	field.num_bits = 32;
	field.out_value = NULL;
	field.in_value = idcode_buffer;

	jtag_add_dr_scan(jtag_info->tap, 1, &field, TAP_IDLE);
	jtag_execute_queue();

	uint32_t idcode = buf_get_u32(idcode_buffer, 0, 32);
	LOG_DEBUG("read 0x%08x", (unsigned int) idcode);
	LOG_DEBUG("---------------");

	return 0;
}

static int or1k_tap_gecko_init(struct or1k_jtag *jtag_info)
{
	LOG_DEBUG("Initialising Gecko5 JTAG TAP");

	/* Put TAP into state where it can talk to the debug interface
	 * by shifting in correct value to IR.
	 */

	/* Ensure TAP is reset - maybe not necessary*/
	jtag_add_tlr();

	// test get id code
	test_get_id_code(jtag_info);

	struct jtag_tap *tap = jtag_info->tap;
	struct scan_field field;
	uint8_t ir_value = OR1K_TAP_INST_DEBUG;

	field.num_bits = tap->ir_length;
	field.out_value = &ir_value;
	field.in_value = NULL;

	jtag_add_ir_scan(tap, &field, TAP_IDLE);

	return jtag_execute_queue();
}

static struct or1k_tap_ip gecko_tap = {
	.name = "gecko",
	.init = or1k_tap_gecko_init,
};

int or1k_tap_gecko_register(void)
{
	list_add_tail(&gecko_tap.list, &tap_list);
	return 0;
}
