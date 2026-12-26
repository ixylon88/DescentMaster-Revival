/* Compile-only against the actual, normalized DOS reference headers.
 * Never link this translation unit into either game executable. */
#include <stddef.h>
#include "inferno.h"
#include "fvi.h"
#define CHECK(n,c) typedef char abi_##n[(c) ? 1 : -1]
CHECK(short_width,sizeof(short)==2);
CHECK(int_width,sizeof(int)==4);
CHECK(long_width,sizeof(long)==4);
CHECK(pointer_width,sizeof(void *)==4);
CHECK(fix_width,sizeof(fix)==4);
CHECK(vector_size,sizeof(vms_vector)==12);
CHECK(query_size,sizeof(fvi_query)==26);
CHECK(query_p0,offsetof(fvi_query,p0)==0);
CHECK(query_p1,offsetof(fvi_query,p1)==4);
CHECK(query_startseg,offsetof(fvi_query,startseg)==8);
CHECK(query_rad,offsetof(fvi_query,rad)==12);
CHECK(query_thisobjnum,offsetof(fvi_query,thisobjnum)==16);
CHECK(query_ignore,offsetof(fvi_query,ignore_obj_list)==18);
CHECK(query_flags,offsetof(fvi_query,flags)==22);
CHECK(info_size,sizeof(fvi_info)==448);
CHECK(info_type,offsetof(fvi_info,hit_type)==0);
CHECK(info_point,offsetof(fvi_info,hit_pnt)==4);
CHECK(info_seg,offsetof(fvi_info,hit_seg)==16);
CHECK(info_side,offsetof(fvi_info,hit_side)==20);
CHECK(info_side_seg,offsetof(fvi_info,hit_side_seg)==24);
CHECK(info_object,offsetof(fvi_info,hit_object)==28);
CHECK(info_norm,offsetof(fvi_info,hit_wallnorm)==32);
CHECK(info_count,offsetof(fvi_info,n_segs)==44);
CHECK(info_list,offsetof(fvi_info,seglist)==48);
