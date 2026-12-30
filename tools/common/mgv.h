/* mgv: encoder of the MGV videos (engine/src/mgv/mgv.txt), for msximg */
#ifndef MGV_H
#define MGV_H

#include "pack.h"

enum { MgvHeadNone, MgvHeadShort, MgvHeadFull };

typedef struct MgvOptions
{
	int head;	/* MgvHead... */
	int seg;	/* bytes of a segment: 8192, 16384 or 0 (no segments) */
	int twopages;	/* frames for the double buffer: from the frame N-2 */
	int skip;	/* frames of the screen for one of the video: 1 to 15 */
	int freq;	/* of the screen: 50 or 60 */
	int loop;
	int load;	/* part of the time, in %, that the decoder can use */
	int image;	/* the Image byte of the header */
	int width, height;
} MgvOptions;

typedef struct MgvStats
{
	int frames, bytes, segments;
	int slow;	/* frames that need more than the part of -load */
	double worst;	/* largest time of a frame, in % of the whole */
} MgvStats;

/* the frames are all of size bytes. A palette is a table of the VDP (two bytes
 * for each color): it is set when the next frame is shown */
void mgv_begin(const MgvOptions *o, int size);
void mgv_palette(const u8 *colors, int first, int num);
void mgv_frame(const u8 *data);
u8 *mgv_end(int *len, MgvStats *stats);

#endif
