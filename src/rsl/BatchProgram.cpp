// cBatchProgram. Names ours, see stages.h
#include "vuprogram.h"

cBatchProgram::cBatchProgram(void *start1, void *end1, void *start2, void *end2, void *start3, void *end3)
{
	parts[0] = new cVuUpload(start1, end1, VU_ADDRESS(&vuPart1), 0);
	parts[1] = new cVuUpload(start2, end2, VU_ADDRESS(&vuPart2), 0);
	parts[2] = new cVuUpload(start3, end3, VU_ADDRESS(&vuPart3), 0);
	size = parts[0]->size + parts[1]->size + parts[2]->size;
}
