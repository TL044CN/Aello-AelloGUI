# Compiles Aello_GUI's own bundled chrome shaders (widget quad/text HLSL, see
# ../shaders) into a consuming app's build output.
#
# Unlike Aello's own aello_add_shaders() - which a consuming app points at ITS OWN
# shader sources - Aello_GUI ships fixed internal shaders as part of the library, so
# there's nothing app-specific for a consumer to point at: aello_gui_add_shaders()
# takes only a target, and reuses Aello's aello_add_shaders() (already globally defined
# once submodules/Aello has been add_subdirectory()'d) against Aello_GUI's own shaders/
# directory instead. IRenderer::loadShader() resolves paths relative to the running
# executable's working directory, so these must land in the CONSUMING app's own build
# output (aello_add_shaders() already does this - it compiles into
# ${CMAKE_CURRENT_BINARY_DIR}/shaders relative to whichever directory scope calls it,
# which is the consuming app's when this wrapper is called from the app's own
# CMakeLists.txt), not in Aello_GUI's own isolated build directory.
#
# Usage:
#   aello_gui_add_shaders(<target>)

# Captured at include() time (this file's own directory), rather than read inside the
# function body via CMAKE_CURRENT_LIST_DIR - which, inside a function, reflects the
# CALLING listfile, not the one that defined the function.
get_filename_component(_AELLO_GUI_SHADER_DIR "${CMAKE_CURRENT_LIST_DIR}/../shaders" ABSOLUTE)
set(AELLO_GUI_SHADER_DIR "${_AELLO_GUI_SHADER_DIR}" CACHE INTERNAL "Aello_GUI shader directory")

function(aello_gui_add_shaders TARGET_NAME)
    # Create a dummy internal target that aello_add_shaders will use
    # The shader compilation creates ${TARGET_NAME}_shaders, so we need a unique internal name
    set(_INTERNAL_TARGET "${TARGET_NAME}_aello_gui_internal")
    add_custom_target(${_INTERNAL_TARGET})
    
    # Compile GUI shaders (this creates ${_INTERNAL_TARGET}_shaders and makes ${_INTERNAL_TARGET} depend on it)
    aello_add_shaders(${_INTERNAL_TARGET} "${AELLO_GUI_SHADER_DIR}")
    
    # Make the real target depend on the GUI shaders
    if(TARGET ${_INTERNAL_TARGET}_shaders)
        add_dependencies(${TARGET_NAME} ${_INTERNAL_TARGET}_shaders)
    endif()
endfunction()
