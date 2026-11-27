# renderengine_base on PC: the target/pc classes call the device core (port/renderengine_pc, which
# records into port/rhi). docs/design_render_pc.md 6.1.
target_link_libraries(${lib} PUBLIC sk8_renderengine_pc)
