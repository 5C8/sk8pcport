// <d3dx9shader.h> for the PC build (graphics lane).
//
// Only the buffer interface name survives: renderengine's ProgramBufferHelper::SourceParameters
// keeps an ID3DXBuffer* member. Shaders are never compiled at run time on PC (design 1.3: the
// RWSH containers are built offline); the type stays opaque.
#ifndef SK8_XDK_SHIM_D3DX9SHADER_H
#define SK8_XDK_SHIM_D3DX9SHADER_H

#include "../renderengine_pc/include/re_pc_d3d9_compat.h"

#ifdef __cplusplus
struct ID3DXBuffer;
#else
typedef struct ID3DXBuffer ID3DXBuffer;
#endif
typedef ID3DXBuffer *LPD3DXBUFFER;

#endif // SK8_XDK_SHIM_D3DX9SHADER_H
