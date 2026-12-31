; The memory of vector unit 1 while it draws, 16 bytes a line. Every program of this folder that is loaded into it
; reserves these places in its section .vudata; the game only uses their addresses, the section is empty.
; Names ours; the structures in C++ are named behind them.
; A program gets the address of the data of its own stage in vi01 and its return address in vi15.

	.vudata
	.align 4
vuData:
vuDataWorld:				; matrix of the model
	.space 64
vuDataView:					; world to camera
	.space 64
vuDataProjection:			; camera to clip space
	.space 64
vuDataViewport:				; clip space to the picture, before the division by w
	.space 64
vuDataViewToClip:			; products, made by vuMultiply: view * projection
	.space 64
vuDataViewToScreen:			; view * projection * viewport
	.space 64
vuDataWorldToClip:			; world * view * projection
	.space 64
vuDataWorldToScreen:		; world * view * projection * viewport
	.space 64
vuDataCamera:				; its place in the world
	.space 16
vuDataLocalCamera:			; the same in the space of the model, made by vuTransform
	.space 16
vuDataStages:				; cStageList::sEntry of 4 stages: routine after a new model, address of the data, two more routines
	.space 64
vuDataShader:				; from cShader: address of vuShader0 ... 7, then routines and the addresses of their data
	.space 64
vuDataScale:				; position = short * scale + offset
	.space 16
vuDataOffset:
	.space 16
vuDataTextureMatrix:
	.space 48
vuDataVertexFormat:			; where the streams of a batch begin: positions, normals, texture coordinates, colours
	.space 16				; weights of the bones, not used, mask for the address of the buffer, output
	.space 16
vuDataConstants:			; sConstants: GIF tag of the first context
	.space 16
	.space 16				; GIF tag of the second context
	.space 16				; colour of the material
	.space 16				; clipping routine, flags (1 culling, 2 fog), output routine, facing (1 or -1)
	.space 16				; 0, 0, offset and scale of the fog
vuDataReturns:				; return addresses, vi14 is the stack pointer
	.space 64
vuDataEmptyTag:				; a GIF tag without data
	.space 16
vuDataPlanes:				; cDisplay's gFrustumPlanes: right, left, top, bottom, far, near
	.space 96
vuDataGuardBand:			; size of the picture against the area that needs no clipping
	.space 16
vuDataPolygon:				; vuClip: a GIF tag and up to 11 corners of 4 * 16 bytes
	.space 720
vuDataPolygon2:
	.space 720
vuDataEnd:
