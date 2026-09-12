# ================ FidelityFX-CACAO ================
# Headers for the CACAO library (ffx-cacao/inc). The DX12 backend sources
# (ffx-cacao/src) are compiled into the integration target when the effect
# is wired up; see README.md.
add_library(ffx_cacao INTERFACE)
target_include_directories(ffx_cacao SYSTEM INTERFACE ${CMAKE_CURRENT_LIST_DIR}/ffx-cacao/inc)
set_target_properties(ffx_cacao PROPERTIES FOLDER "External/FidelityFX-CACAO")

# Backend-agnostic settings/constants math (plain C, no D3D12 dependency).
# Built with warnings off like the rest of External/.
add_library(ffx_cacao_math STATIC ffx-cacao/src/ffx_cacao.cpp)
target_include_directories(ffx_cacao_math PUBLIC ${CMAKE_CURRENT_LIST_DIR}/ffx-cacao/inc)
set_target_properties(ffx_cacao_math PROPERTIES FOLDER "External/FidelityFX-CACAO")
