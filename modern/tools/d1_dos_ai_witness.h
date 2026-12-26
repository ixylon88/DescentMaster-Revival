#ifndef D1_DOS_AI_WITNESS_H
#define D1_DOS_AI_WITNESS_H

/* Only the prospective diagnostic is gated by these predicates. */
int d1w_eligible(int level, int frame, int slot);
int d1w_active(void);
int d1w_query_active(void);
void d1w_begin(int level, int frame, long game_time, long frame_time,
               int difficulty, int slot, int signature, int type);
void d1w_player(int slot, int signature, int type);
void d1w_fallback(int branch);
void d1w_query(int seg, long radius, int slot, int flags);
void d1w_point(int role, long x, long y, long z);
void d1w_wrapper_enter(void);
void d1w_pass_enter(int retry, long radius, int visited, int ordinal);
void d1w_pass_exit(int kind, int seg);
void d1w_wrapper_exit(int kind, int seg);
void d1w_caller_exit(int result, int qualified_dot, long dot, long fov);
void d1w_export(void);
#endif
