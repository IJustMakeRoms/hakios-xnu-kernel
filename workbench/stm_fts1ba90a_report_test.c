/*
 * Host tests for the SM-T510's ST FTS1BA90A event decoder and contact tracker.
 * These exercise the portable wire-format code, not the tablet's I2C hardware.
 */
#include <stdio.h>
#include <string.h>
#include "board/stm_fts1ba90a_report.h"

static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static void
make_event(uint8_t e[STM_FTS_EVENT_SIZE], unsigned id, unsigned action,
    unsigned x, unsigned y)
{
	memset(e, 0, STM_FTS_EVENT_SIZE);
	e[0] = (uint8_t)((action << 6) | (id << 2) | STM_FTS_EVENT_COORD);
	e[1] = (uint8_t)(x >> 4);
	e[2] = (uint8_t)(y >> 4);
	e[3] = (uint8_t)(((x & 0x0f) << 4) | (y & 0x0f));
	e[4] = 12;
	e[5] = 8;
	e[6] = (uint8_t)(0x40 | 0x23);
	e[7] = 0x80;
}

static void
decode_valid(void)
{
	uint8_t event[STM_FTS_EVENT_SIZE];
	struct stm_fts_contact c;

	make_event(event, 7, STM_FTS_ACTION_DOWN, 0x456, 0x789);
	CHECK(stm_fts_decode_coordinate(event, &c));
	CHECK(c.id == 7 && c.action == STM_FTS_ACTION_DOWN);
	CHECK(c.x == 0x456 && c.y == 0x789);
	CHECK(c.major == 12 && c.minor == 8 && c.pressure == 0x23);
	CHECK(c.touch_type == 1);
	make_event(event, 0, STM_FTS_ACTION_MOVE, 1199, 1919);
	CHECK(stm_fts_decode_coordinate(event, &c));
	CHECK(c.x == 1199 && c.y == 1919);
}

static void
decode_rejects(void)
{
	uint8_t event[STM_FTS_EVENT_SIZE];
	struct stm_fts_contact c;

	make_event(event, 1, STM_FTS_ACTION_NONE, 10, 10);
	CHECK(!stm_fts_decode_coordinate(event, &c));
	make_event(event, 10, STM_FTS_ACTION_DOWN, 10, 10);
	CHECK(!stm_fts_decode_coordinate(event, &c));
	make_event(event, 1, STM_FTS_ACTION_DOWN, 1200, 10);
	CHECK(!stm_fts_decode_coordinate(event, &c));
	make_event(event, 1, STM_FTS_ACTION_DOWN, 10, 1920);
	CHECK(!stm_fts_decode_coordinate(event, &c));
	event[0] = (uint8_t)((STM_FTS_ACTION_DOWN << 6) | (1 << 2) | 1);
	CHECK(!stm_fts_decode_coordinate(event, &c));
	CHECK(!stm_fts_decode_coordinate(NULL, &c));
	CHECK(!stm_fts_decode_coordinate(event, NULL));
}

static void
contact_lifecycle(void)
{
	struct stm_fts_contacts state = { 0 };
	struct stm_fts_contact c = { .id = 3, .action = STM_FTS_ACTION_DOWN };

	CHECK(stm_fts_track_contact(&state, &c));
	CHECK(state.active == (1u << 3));
	CHECK(!stm_fts_track_contact(&state, &c)); /* duplicate down */
	c.action = STM_FTS_ACTION_MOVE;
	CHECK(stm_fts_track_contact(&state, &c));
	c.action = STM_FTS_ACTION_UP;
	CHECK(stm_fts_track_contact(&state, &c));
	CHECK(state.active == 0);
	CHECK(!stm_fts_track_contact(&state, &c)); /* duplicate up */
	c.id = 10;
	CHECK(!stm_fts_track_contact(&state, &c));
	c.id = 2;
	c.action = STM_FTS_ACTION_DOWN;
	CHECK(stm_fts_track_contact(&state, &c));
	c.id = 9;
	CHECK(stm_fts_track_contact(&state, &c));
	CHECK(stm_fts_take_active(&state) == ((1u << 2) | (1u << 9)));
	CHECK(state.active == 0);
	CHECK(stm_fts_take_active(&state) == 0);
}

int
main(int argc, char **argv)
{
	static const struct { const char *name; void (*run)(void); } tests[] = {
		{ "decode_valid", decode_valid },
		{ "decode_rejects", decode_rejects },
		{ "contact_lifecycle", contact_lifecycle }
	};
	if (argc == 1) {
		for (unsigned i = 0; i < sizeof(tests) / sizeof(tests[0]); i++)
			puts(tests[i].name);
		return 0;
	}
	for (unsigned i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
		if (strcmp(argv[1], tests[i].name) == 0) {
			tests[i].run();
			fprintf(stderr, "%-20s %s\n", argv[1], failures ? "FAILED" : "ok");
			return failures ? 1 : 0;
		}
	}
	fprintf(stderr, "unknown scenario: %s\n", argv[1]);
	return 2;
}
