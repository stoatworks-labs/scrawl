#pragma once

#include <FFGLSDK.h>

namespace scrawl
{
/**
    The GL state this plugin changes, captured so it can be put back.

    Boreal's, which is vectrix's, which is `resolume-scopes`' `Scopes.cpp`,
    unchanged, because the requirement is unchanged: FFGL requires the context to be returned in a
    default state, and Resolume renders the rest of the composition with
    whatever it finds. A plugin that leaves additive blending on is a plugin
    that makes the *next* effect in the chain look broken, which is where the
    bug report will come from.

    Scrawl adds the blend equation (its strokes are drawn with GL_MAX, which
    would make every later effect in the chain draw as a union) and the bound
    program.

    `ScopedGLState` is boreal's addition. The renderer has several early
    returns -- a buffer that would not allocate, a shader that did not compile,
    a sample count of one -- and every one of them has to put the state back.
    Doing that by hand at each `return` is how one of them ends up missing it.

    **The host's bindings are put back, not zeroed** (boreal's and langton's
    shape, 0.1.1): the program, the draw and read framebuffers, and the 2-D
    texture on each of units 0-7. The composite binds three units by hand and
    GL_FRAMEBUFFER (draw AND read) to the host's FBO, so up to 0.1.0 a host that
    kept textures bound, or a read framebuffer apart from its draw one, found
    them at 0 or moved. InitGL and DeInitGL take the same guard: building the
    quad through ffglex left the host's vertex array and array buffer at 0
    (`sctest --state`, with the host's own bindings, through InitGL, frames and
    DeInitGL).
*/
struct SavedGLState
{
	GLint viewport[ 4 ];
	GLboolean blend;
	GLint blendSrcRGB;
	GLint blendDstRGB;
	GLint blendSrcAlpha;
	GLint blendDstAlpha;
	GLint blendEquationRGB;
	GLint blendEquationAlpha;
	GLint program;
	GLboolean programPointSize;
	GLfloat clearColour[ 4 ];
	GLboolean depthTest;
	GLboolean cullFace;
	GLboolean scissorTest;
	GLint vertexArray;
	GLint arrayBuffer;
	GLint activeTexture;
	GLint drawFramebuffer;
	GLint readFramebuffer;
	/// The 2-D binding on units 0-7. The composite binds 0-2 by hand; the rest
	/// are cheap insurance against a pass added later.
	static constexpr int kUnits = 8;
	GLint textures[ kUnits ];

	void Capture()
	{
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		for( int unit = 0; unit < kUnits; ++unit )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &textures[ unit ] );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glGetIntegerv( GL_VIEWPORT, viewport );
		//The clear colour is state too, and the passes clear their buffers
		//with their own. A host that clears with its colour after we return
		//would otherwise clear to ours -- and an offline harness never sees
		//it, because it sets its own before every frame.
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		//FFGL promises the host hands over default state, but these three
		//would silently eat geometry if one did not: a depth test rejects
		//overlapping triangles at the same depth, culling drops the ones a
		//fold turns over, a scissor clips a pass. Off for our passes, and
		//put back as found.
		depthTest   = glIsEnabled( GL_DEPTH_TEST );
		cullFace    = glIsEnabled( GL_CULL_FACE );
		scissorTest = glIsEnabled( GL_SCISSOR_TEST );
		blend = glIsEnabled( GL_BLEND );
		glGetIntegerv( GL_BLEND_SRC_RGB, &blendSrcRGB );
		glGetIntegerv( GL_BLEND_DST_RGB, &blendDstRGB );
		glGetIntegerv( GL_BLEND_SRC_ALPHA, &blendSrcAlpha );
		glGetIntegerv( GL_BLEND_DST_ALPHA, &blendDstAlpha );
		glGetIntegerv( GL_BLEND_EQUATION_RGB, &blendEquationRGB );
		glGetIntegerv( GL_BLEND_EQUATION_ALPHA, &blendEquationAlpha );
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		programPointSize = glIsEnabled( GL_PROGRAM_POINT_SIZE );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
	}

	void Restore() const
	{
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		//Both ways: a restore that only re-enabled would leave a test on for
		//the host that it had off.
		( depthTest ? glEnable : glDisable )( GL_DEPTH_TEST );
		( cullFace ? glEnable : glDisable )( GL_CULL_FACE );
		( scissorTest ? glEnable : glDisable )( GL_SCISSOR_TEST );
		glBlendFuncSeparate( blendSrcRGB, blendDstRGB, blendSrcAlpha, blendDstAlpha );
		glBlendEquationSeparate( static_cast< GLenum >( blendEquationRGB ), static_cast< GLenum >( blendEquationAlpha ) );
		glUseProgram( static_cast< GLuint >( program ) );
		if( blend )
			glEnable( GL_BLEND );
		else
			glDisable( GL_BLEND );
		if( programPointSize )
			glEnable( GL_PROGRAM_POINT_SIZE );
		else
			glDisable( GL_PROGRAM_POINT_SIZE );
		//Put back the host's, not 0: a host that keeps a vertex array bound
		//across plugin calls would otherwise find it gone.
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		//Both, separately: the composite binds GL_FRAMEBUFFER (draw AND read)
		//to the host's FBO, which loses a read binding the host kept apart.
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		for( int unit = kUnits - 1; unit >= 0; --unit )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( textures[ unit ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
	}
};

/// Capture on the way in, restore on the way out, whichever way out it is.
struct ScopedGLState
{
	SavedGLState saved;

	ScopedGLState()
	{
		saved.Capture();
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_CULL_FACE );
		glDisable( GL_SCISSOR_TEST );
		//Every binding made on "the active unit" (the targets' allocations)
		//lands on unit 0, which is saved, not on whichever unit the host left
		//active.
		glActiveTexture( GL_TEXTURE0 );
	}
	~ScopedGLState()
	{
		saved.Restore();
	}

	ScopedGLState( const ScopedGLState& ) = delete;
	ScopedGLState& operator=( const ScopedGLState& ) = delete;
};

/// Unbind texture units 1 .. count-1 by hand, leaving unit 0 active.
///
/// Call it after the draw, inside the scope of a pass that binds THREE or
/// more units. Every `ffglex::Scoped2DTextureBinding` clears to 0 on exit on
/// whichever unit is active THEN, and every `ScopedSamplerActivation` sets
/// unit 0 on exit -- so unwinding three interleaved pairs clears unit 2, sets
/// unit 0, and then "clears unit 1" on unit 0. Unit 1 stays bound into the
/// host's context, and after DeInitGL it is a deleted texture. Two pairs
/// happen to unwind correctly, which is why the pattern looked safe.
inline void releaseTextureUnits( int count )
{
	for( int unit = count - 1; unit >= 1; --unit )
	{
		glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
		glBindTexture( GL_TEXTURE_2D, 0 );
	}
	glActiveTexture( GL_TEXTURE0 );
}

/// Unbind texture units 0 .. count-1 and leave unit 0 active. For a pass
/// that binds its units by hand -- the composite binds three, past what
/// the scoped bindings can unwind (see above).
inline void unbindTextureUnits( int count )
{
	for( int unit = count - 1; unit >= 0; --unit )
	{
		glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
		glBindTexture( GL_TEXTURE_2D, 0 );
	}
}

/// Bind `texture` to `unit` by hand.
inline void bindUnit( int unit, GLuint texture )
{
	glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
	glBindTexture( GL_TEXTURE_2D, texture );
}


} // namespace scrawl
