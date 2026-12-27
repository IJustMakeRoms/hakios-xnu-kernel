/*
 * ST FTS1BA90A event records for the SM-T510.
 *
 * The controller returns fixed eight-byte FIFO records. This header contains
 * only the wire-format decoder and contact-state bookkeeping; I2C, power,
 * interrupts and scheduling belong to the board driver.
 *
 * Coordinates are 12-bit values. The panel is 1200x1920 (max 1199, 1919).
 * The vendor action field is 0=none, 1=press, 2=move, 3=release.
 */
#ifndef _HAKIOS_STM_FTS1BA90A_REPORT_H_
#define _HAKIOS_STM_FTS1BA90A_REPORT_H_

#include <stdbool.h>
#include <stdint.h>

#define STM_FTS_EVENT_SIZE       8u
#define STM_FTS_EVENT_COORD      0u
#define STM_FTS_MAX_CONTACTS     10u
#define STM_FTS_PANEL_MAX_X      1199u
#define STM_FTS_PANEL_MAX_Y      1919u

enum stm_fts_action {
	STM_FTS_ACTION_NONE = 0,
	STM_FTS_ACTION_DOWN = 1,
	STM_FTS_ACTION_MOVE = 2,
	STM_FTS_ACTION_UP = 3
};

struct stm_fts_contact {
	uint8_t id;
	uint8_t action;
	uint8_t touch_type;
	uint8_t pressure;
	uint8_t major;
	uint8_t minor;
	uint16_t x;
	uint16_t y;
};

struct stm_fts_contacts {
	uint16_t active;
};

static inline bool
stm_fts_decode_coordinate(const uint8_t event[STM_FTS_EVENT_SIZE],
    struct stm_fts_contact *contact)
{
	uint8_t id, action;

	if (event == 0 || contact == 0)
		return false;
	if ((event[0] & 0x03u) != STM_FTS_EVENT_COORD)
		return false;

	id = (uint8_t)((event[0] >> 2) & 0x0fu);
	action = (uint8_t)(event[0] >> 6);
	if (id >= STM_FTS_MAX_CONTACTS || action == STM_FTS_ACTION_NONE)
		return false;

	contact->id = id;
	contact->action = action;
	contact->x = (uint16_t)(((uint16_t)event[1] << 4) | (event[3] >> 4));
	contact->y = (uint16_t)(((uint16_t)event[2] << 4) | (event[3] & 0x0fu));
	contact->touch_type = (uint8_t)(((event[6] >> 6) << 2) | (event[7] >> 6));
	contact->pressure = (uint8_t)(event[6] & 0x3fu);
	contact->major = event[4];
	contact->minor = event[5];

	if (contact->x > STM_FTS_PANEL_MAX_X ||
	    contact->y > STM_FTS_PANEL_MAX_Y)
		return false;
	return true;
}

/*
 * Update contact state before posting to HakiOS. Returns false for a duplicate
 * DOWN, MOVE/UP for an inactive contact, or a malformed action. A caller must
 * post DOWN/MOVE/UP only when this function returns true.
 */
static inline bool
stm_fts_track_contact(struct stm_fts_contacts *contacts,
    const struct stm_fts_contact *contact)
{
	uint16_t bit;

	if (contacts == 0 || contact == 0 ||
	    contact->id >= STM_FTS_MAX_CONTACTS)
		return false;

	bit = (uint16_t)(1u << contact->id);
	switch (contact->action) {
	case STM_FTS_ACTION_DOWN:
		if (contacts->active & bit)
			return false;
		contacts->active |= bit;
		return true;
	case STM_FTS_ACTION_MOVE:
		return (contacts->active & bit) != 0;
	case STM_FTS_ACTION_UP:
		if ((contacts->active & bit) == 0)
			return false;
		contacts->active &= (uint16_t)~bit;
		return true;
	default:
		return false;
	}
}

/* Atomically take the current active-contact set for release-all handling. */
static inline uint16_t
stm_fts_take_active(struct stm_fts_contacts *contacts)
{
	uint16_t active;

	if (contacts == 0)
		return 0;
	active = contacts->active;
	contacts->active = 0;
	return active;
}

#endif /* _HAKIOS_STM_FTS1BA90A_REPORT_H_ */
