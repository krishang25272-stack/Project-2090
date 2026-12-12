"""Add an adjustable color grade to the open level in Unreal Editor 5.8.4."""

import unreal


ACTOR_LABEL = "PP_2090_Atmosphere"
PRIORITY = -1.0
BLEND_WEIGHT = 0.65
SATURATION = 0.88  # 1.0 is neutral.
MIDTONE_GAMMA = (0.98, 1.0, 1.035, 1.0)  # Red, green, blue, and overall.


def setup_atmosphere():
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if level_editor.is_in_play_in_editor():
        unreal.log_warning("Stop Play In Editor before running setup_atmosphere.")
        return

    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    world_settings = world.get_world_settings() if world else None
    original_level = level_editor.get_current_level()
    if not world_settings or not original_level:
        unreal.log_warning("Open a level before running setup_atmosphere.")
        return

    persistent_level = world_settings.get_level()
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in actors.get_all_level_actors():
        if not isinstance(actor, unreal.PostProcessVolume) or actor.get_level() != persistent_level:
            continue
        if (
            actor.actor_has_tag(ACTOR_LABEL)
            or actor.get_actor_label().casefold() == ACTOR_LABEL.casefold()
        ):
            unreal.log(f"{ACTOR_LABEL} already exists in the persistent level. Creation skipped.")
            return

    data_layers = unreal.get_editor_subsystem(unreal.DataLayerEditorSubsystem)
    if data_layers and data_layers.get_actor_editor_context_current_external_data_layer():
        unreal.log_warning("Clear the active External Data Layer before running setup_atmosphere.")
        return

    settings = unreal.PostProcessSettings()
    settings.set_editor_property("override_color_saturation", True)
    settings.set_editor_property("color_saturation", unreal.Vector4(1.0, 1.0, 1.0, SATURATION))
    settings.set_editor_property("override_color_gamma_midtones", True)
    settings.set_editor_property("color_gamma_midtones", unreal.Vector4(*MIDTONE_GAMMA))

    # Actor spawning uses the current editing level, which can be a sublevel.
    switch_level = original_level != persistent_level
    try:
        if switch_level:
            level_editor.set_current_level_by_name(persistent_level.get_outer().get_name())
            if level_editor.get_current_level() != persistent_level:
                raise RuntimeError("Make the persistent level current in the Levels panel and retry.")

        with unreal.ScopedEditorTransaction(f"Create {ACTOR_LABEL}"):
            volume = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector())
            if volume is None:
                raise RuntimeError("Could not spawn the post process volume. Check the level lock.")

            volume.modify()
            # Keep the new volume global even when a regular Data Layer was active.
            if data_layers and not data_layers.remove_actor_from_all_data_layers(volume):
                raise RuntimeError("Clear the active Data Layer, undo the creation, and retry.")

            volume.set_actor_label(ACTOR_LABEL)
            volume.set_editor_property("tags", [unreal.Name(ACTOR_LABEL)])
            volume.set_editor_property("priority", PRIORITY)
            volume.set_editor_property("blend_weight", BLEND_WEIGHT)
            volume.set_editor_property("settings", settings)
            volume.set_editor_property("unbound", True)
    finally:
        if switch_level and level_editor.get_current_level() != original_level:
            level_editor.set_current_level_by_name(original_level.get_outer().get_name())
            if level_editor.get_current_level() != original_level:
                unreal.log_warning("Select your previous editing level in the Levels panel.")

    unreal.log(f"Created {ACTOR_LABEL} in the persistent level. The level is unsaved.")


if __name__ == "__main__":
    setup_atmosphere()
