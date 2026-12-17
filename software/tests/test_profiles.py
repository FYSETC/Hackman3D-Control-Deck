from hackman_control_deck.models import Action, Profile, RgbSettings, matching_chord
from hackman_control_deck.profile_store import ProfileStore


def test_rgb_settings_round_trip(tmp_path) -> None:
    store = ProfileStore(tmp_path)
    profile = Profile(name="RGB")
    profile.rgb = RgbSettings(
        night_enabled=True,
        night_color="#FF087F",
        day_enabled=False,
        day_color="#FF087F",
        led_count=16,
        key_press_colors={"1": "#00FF00", "2": "#0000FF", "16": "#FFAA00"},
    )
    store.save(profile)

    loaded = store.load("RGB")
    assert loaded.rgb.night_enabled is True
    assert loaded.rgb.night_color == "#FF087F"
    assert loaded.rgb.led_count == 16
    assert loaded.rgb.press_color_for("1") == "#00FF00"
    assert loaded.rgb.press_color_for("3") == "#0000FF"
    assert loaded.rgb.press_color_for("16") == "#FFAA00"


def test_profile_round_trip(tmp_path) -> None:
    store = ProfileStore(tmp_path)
    profile = Profile(name="Fusion 360")
    profile.keys["1"] = Action("shortcut", "CTRL+S", "Save")
    store.save(profile)

    loaded = store.load("Fusion 360")
    assert loaded.name == "Fusion 360"
    assert loaded.keys["1"] == Action("shortcut", "CTRL+S", "Save")
    assert len(loaded.keys) == 16


def test_key_combinations_round_trip_and_prefer_three_keys(tmp_path) -> None:
    store = ProfileStore(tmp_path)
    profile = Profile(name="Chords")
    profile.chords["1+2"] = Action("shortcut", "CTRL+C", "Two keys")
    profile.chords["1+2+3"] = Action("system", "volume_mute", "Three keys")
    store.save(profile)

    loaded = store.load("Chords")

    assert loaded.chords["1+2"].label == "Two keys"
    assert matching_chord(loaded.chords, {"1", "2", "3"}) == (
        "1+2+3",
        loaded.chords["1+2+3"],
    )


def test_profile_rename_preserves_actions(tmp_path) -> None:
    store = ProfileStore(tmp_path)
    profile = store.create("Design")
    profile.keys["2"] = Action("launch", "/Applications/FreeCAD.app", "FreeCAD")
    store.save(profile)

    renamed = store.rename("Design", "CAD")

    assert store.list_profiles() == ["CAD"]
    assert renamed.keys["2"].value == "/Applications/FreeCAD.app"


def test_profile_delete_recreates_default_when_last_profile_is_removed(tmp_path) -> None:
    store = ProfileStore(tmp_path)
    store.create("Temporary")

    store.delete("Temporary")

    assert store.list_profiles() == ["Default"]


def test_profile_names_cannot_overwrite_an_existing_profile(tmp_path) -> None:
    store = ProfileStore(tmp_path)
    store.create("Work")

    try:
        store.create("Work")
    except FileExistsError:
        pass
    else:
        raise AssertionError("Duplicate profile should have been rejected")


def test_profile_can_reset_all_nine_keys() -> None:
    profile = Profile(name="Editing")
    profile.keys["1"] = Action("shortcut", "CMD+S", "Save")
    profile.keys["16"] = Action("system", "volume_up", "Volume")

    profile.reset_keys()

    assert len(profile.keys) == 16
    assert all(action.type == "none" for action in profile.keys.values())
    assert profile.keys["1"].label == "Key 1"
    assert profile.keys["16"].label == "Key 16"


def test_reset_controls_clears_rgb_press_colors() -> None:
    profile = Profile(name="Lights")
    profile.rgb.set_press_color("1", "#112233")
    profile.rgb.set_press_color("5", "#445566")
    profile.rgb.night_enabled = True
    profile.rgb.night_color = "#112233"
    profile.rgb.day_enabled = True
    profile.rgb.day_color = "#ABCDEF"

    profile.reset_controls(tuple(str(index) for index in range(1, 10)))

    assert profile.rgb.key_press_colors == {}
    assert profile.rgb.press_color_for("1") == "#0000FF"
    assert profile.rgb.press_color_for("5") == "#0000FF"
    assert profile.rgb.night_enabled is False
    assert profile.rgb.day_enabled is True
    assert profile.rgb.night_color == "#FF087F"
    assert profile.rgb.day_color == "#FF087F"
    assert profile.rgb.led_count == 16


def test_profile_supports_hcd_plus_controls() -> None:
    profile = Profile(name="HCD Plus")

    profile.ensure_controls(12, 2)
    profile.keys["12"] = Action("shortcut", "CTRL+S", "Save")
    profile.keys["P1"] = Action("system", "volume_mute", "Mute")
    profile.reset_controls(("12", "P1", "P2"))

    assert len(profile.keys) == 18
    assert profile.keys["12"].label == "Key 12"
    assert profile.keys["P1"].label == "Encoder 1 click"
    assert profile.keys["P2"].label == "Encoder 2 click"
    assert profile.encoder_modes == {"1": "volume", "2": "microphone"}


def test_profiles_are_isolated_by_hardware_model(tmp_path) -> None:
    store = ProfileStore(tmp_path, model_identifier="HCD-BASE")
    base = store.create("Workshop")
    base.keys["1"] = Action("shortcut", "CTRL+B", "Base")
    store.save(base)

    store.set_model("HCD-PLUS")
    plus = store.create("Workshop")
    plus.ensure_controls(12, 2)
    plus.keys["1"] = Action("shortcut", "CTRL+P", "Plus")
    store.save(plus)

    assert store.load("Workshop").keys["1"].label == "Plus"
    store.set_model("HCD-BASE")
    assert store.load("Workshop").keys["1"].label == "Base"


def test_short_and_long_press_actions_round_trip(tmp_path) -> None:
    store = ProfileStore(tmp_path)
    profile = Profile(name="Automation")
    profile.keys["1"] = Action(
        type="shortcut",
        value="CMD+S",
        label="Build",
        long_type="launch",
        long_value="/Applications/Terminal.app",
        long_label="Terminal",
        long_press_ms=900,
        long_icon_data="favicon-payload",
        long_icon_source="auto",
    )
    store.save(profile)

    loaded = store.load("Automation").keys["1"]

    assert loaded.type == "shortcut"
    assert loaded.value == "CMD+S"
    assert loaded.long_type == "launch"
    assert loaded.long_value == "/Applications/Terminal.app"
    assert loaded.long_press_ms == 900
    assert loaded.long_icon_data == "favicon-payload"
    assert loaded.long_icon_source == "auto"
    assert loaded.long_action().icon_data == "favicon-payload"


def test_legacy_sequences_keep_their_first_action() -> None:
    action = Action.from_dict(
        {
            "sequence": [
                {"type": "shortcut", "value": "CMD+S", "label": "Save"},
                {"type": "text", "value": "Done", "label": "Confirmation"},
            ],
            "long_sequence": [
                {
                    "type": "launch",
                    "value": "/Applications/Terminal.app",
                    "label": "Terminal",
                }
            ],
            "long_press_ms": 900,
        }
    )

    assert (action.type, action.value, action.label) == ("shortcut", "CMD+S", "Save")
    assert (action.long_type, action.long_value, action.long_label) == (
        "launch",
        "/Applications/Terminal.app",
        "Terminal",
    )


def test_profile_export_import_duplicate_and_backup(tmp_path) -> None:
    source_store = ProfileStore(tmp_path / "source")
    profile = source_store.create("CAD")
    profile.keys["2"] = Action("launch", "/Applications/FreeCAD.app", "FreeCAD")
    source_store.save(profile)
    exported = tmp_path / "CAD.hcdprofile"
    backup = tmp_path / "profiles.hcdbackup"
    source_store.export_profile("CAD", exported)
    source_store.export_backup(backup)

    duplicate = source_store.duplicate("CAD")
    target_store = ProfileStore(tmp_path / "target")
    imported = target_store.import_profile(exported)
    restored = target_store.import_backup(backup)

    assert duplicate.name == "CAD Copy"
    assert imported.keys["2"].label == "FreeCAD"
    assert restored[0].name == "CAD 2"
