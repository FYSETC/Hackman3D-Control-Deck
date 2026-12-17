from __future__ import annotations

from dataclasses import asdict, dataclass, field
from typing import Any


ACTION_TYPES = ("none", "shortcut", "system", "text", "open_url", "launch")

DEFAULT_RGB_NIGHT_COLOR = "#FF087F"
DEFAULT_RGB_DAY_COLOR = "#FF087F"
DEFAULT_RGB_PRESS_COLOR = "#0000FF"
MAX_RGB_LED_COUNT = 16
DEFAULT_RGB_LED_COUNT = MAX_RGB_LED_COUNT


def _normalize_hex_color(value: object, fallback: str) -> str:
    text = str(value or "").strip()
    if text.startswith("#"):
        text = text[1:]
    if len(text) != 6:
        return fallback.upper()
    try:
        int(text, 16)
    except ValueError:
        return fallback.upper()
    return f"#{text.upper()}"


@dataclass(slots=True)
class RgbSettings:
    night_enabled: bool = False
    night_color: str = DEFAULT_RGB_NIGHT_COLOR
    day_enabled: bool = True
    day_color: str = DEFAULT_RGB_DAY_COLOR
    led_count: int = DEFAULT_RGB_LED_COUNT
    key_press_colors: dict[str, str] = field(default_factory=dict)

    def press_color_for(self, key_id: str) -> str:
        return _normalize_hex_color(
            self.key_press_colors.get(str(key_id), DEFAULT_RGB_PRESS_COLOR),
            DEFAULT_RGB_PRESS_COLOR,
        )

    def set_press_color(self, key_id: str, color: str) -> None:
        self.key_press_colors[str(key_id)] = _normalize_hex_color(
            color, DEFAULT_RGB_PRESS_COLOR
        )

    def reset_press_colors(self) -> None:
        self.key_press_colors.clear()

    def reset_mode_colors(self) -> None:
        self.night_enabled = False
        self.day_enabled = True
        self.night_color = DEFAULT_RGB_NIGHT_COLOR
        self.day_color = DEFAULT_RGB_DAY_COLOR

    @classmethod
    def from_dict(cls, data: dict[str, Any] | None) -> RgbSettings:
        if not isinstance(data, dict):
            return cls()
        try:
            led_count = int(data.get("led_count", DEFAULT_RGB_LED_COUNT))
        except (TypeError, ValueError):
            led_count = DEFAULT_RGB_LED_COUNT
        night_enabled = bool(data.get("night_enabled", False))
        day_enabled = bool(data.get("day_enabled", True))
        if night_enabled and day_enabled:
            day_enabled = False
        colors: dict[str, str] = {}
        raw_colors = data.get("key_press_colors", {})
        if isinstance(raw_colors, dict):
            for key, value in raw_colors.items():
                identifier = str(key)
                if identifier.isdigit() and 1 <= int(identifier) <= MAX_RGB_LED_COUNT:
                    colors[identifier] = _normalize_hex_color(
                        value, DEFAULT_RGB_PRESS_COLOR
                    )
        return cls(
            night_enabled=night_enabled,
            night_color=_normalize_hex_color(
                data.get("night_color", DEFAULT_RGB_NIGHT_COLOR),
                DEFAULT_RGB_NIGHT_COLOR,
            ),
            day_enabled=day_enabled,
            day_color=_normalize_hex_color(
                data.get("day_color", DEFAULT_RGB_DAY_COLOR),
                DEFAULT_RGB_DAY_COLOR,
            ),
            led_count=max(1, min(MAX_RGB_LED_COUNT, led_count)),
            key_press_colors=colors,
        )


@dataclass(slots=True)
class Action:
    type: str = "none"
    value: str = ""
    label: str = "Unassigned"
    long_type: str = "none"
    long_value: str = ""
    long_label: str = "No long-press action"
    long_press_ms: int = 650
    icon_data: str = ""
    icon_source: str = ""
    long_icon_data: str = ""
    long_icon_source: str = ""

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> Action:
        short_data = data
        legacy_short = data.get("sequence", [])
        if isinstance(legacy_short, list) and legacy_short and isinstance(legacy_short[0], dict):
            short_data = legacy_short[0]

        long_data: dict[str, Any] = {}
        legacy_long = data.get("long_sequence", [])
        if isinstance(legacy_long, list) and legacy_long and isinstance(legacy_long[0], dict):
            long_data = legacy_long[0]

        action_type = str(short_data.get("type", "none"))
        if action_type not in ACTION_TYPES:
            action_type = "none"
        long_type = str(long_data.get("type", data.get("long_type", "none")))
        if long_type not in ACTION_TYPES:
            long_type = "none"
        try:
            long_press_ms = int(data.get("long_press_ms", 650))
        except (TypeError, ValueError):
            long_press_ms = 650
        icon_data = str(data.get("icon_data", ""))
        icon_source = str(data.get("icon_source", ""))
        if icon_source not in {"auto", "custom"}:
            icon_source = "auto" if action_type == "open_url" and icon_data else ""
        long_icon_data = str(data.get("long_icon_data", ""))
        long_icon_source = str(data.get("long_icon_source", ""))
        if long_icon_source not in {"auto", "custom"}:
            long_icon_source = "auto" if long_type == "open_url" and long_icon_data else ""
        return cls(
            type=action_type,
            value=str(short_data.get("value", "")),
            label=str(short_data.get("label", "Unassigned")),
            long_type=long_type,
            long_value=str(long_data.get("value", data.get("long_value", ""))),
            long_label=str(long_data.get("label", data.get("long_label", "No long-press action"))),
            long_press_ms=max(200, min(5000, long_press_ms)),
            icon_data=icon_data,
            icon_source=icon_source,
            long_icon_data=long_icon_data,
            long_icon_source=long_icon_source,
        )

    def long_action(self) -> Action:
        return Action(
            type=self.long_type,
            value=self.long_value,
            label=self.long_label,
            icon_data=self.long_icon_data,
            icon_source=self.long_icon_source,
        )


def default_key_actions() -> dict[str, Action]:
    return {
        str(index): Action(label=f"Key {index}")
        for index in range(1, MAX_RGB_LED_COUNT + 1)
    }


def control_identifiers(key_count: int, potentiometer_count: int = 0) -> tuple[str, ...]:
    keys = tuple(str(index) for index in range(1, max(0, key_count) + 1))
    encoder_clicks = tuple(
        f"P{index}" for index in range(1, max(0, potentiometer_count) + 1)
    )
    return keys + encoder_clicks


def default_control_action(identifier: str) -> Action:
    if identifier.startswith("P"):
        return Action(label=f"Encoder {identifier[1:]} click")
    return Action(label=f"Key {identifier}")


def matching_chord(
    chords: dict[str, Action], pressed_identifiers: set[str]
) -> tuple[str, Action] | None:
    """Return the most specific configured chord contained in the pressed keys."""
    matches = [
        (key, action)
        for key, action in chords.items()
        if set(key.split("+")) <= pressed_identifiers
    ]
    if not matches:
        return None
    return max(matches, key=lambda item: (len(item[0].split("+")), item[0]))


@dataclass(slots=True)
class Profile:
    name: str = "Default"
    keys: dict[str, Action] = field(default_factory=default_key_actions)
    encoder_modes: dict[str, str] = field(
        default_factory=lambda: {"1": "volume", "2": "microphone"}
    )
    chords: dict[str, Action] = field(default_factory=dict)
    rgb: RgbSettings = field(default_factory=RgbSettings)

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)

    def reset_keys(self) -> None:
        self.keys = default_key_actions()

    def ensure_controls(self, key_count: int, potentiometer_count: int = 0) -> None:
        for identifier in control_identifiers(key_count, potentiometer_count):
            self.keys.setdefault(identifier, default_control_action(identifier))
        defaults = ("volume", "microphone")
        for index in range(1, max(0, potentiometer_count) + 1):
            self.encoder_modes.setdefault(
                str(index), defaults[index - 1] if index <= len(defaults) else "volume"
            )

    def reset_controls(self, identifiers: tuple[str, ...]) -> None:
        for identifier in identifiers:
            self.keys[identifier] = default_control_action(identifier)
        self.rgb.reset_press_colors()
        self.rgb.reset_mode_colors()
        self.rgb.led_count = DEFAULT_RGB_LED_COUNT

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> Profile:
        profile = cls(name=str(data.get("name", "Default")))
        raw_keys = data.get("keys", {})
        if isinstance(raw_keys, dict):
            for key_id, value in raw_keys.items():
                identifier = str(key_id)
                valid_key = identifier.isdigit() and 1 <= int(identifier) <= 64
                valid_pot = (
                    identifier.startswith("P")
                    and identifier[1:].isdigit()
                    and 1 <= int(identifier[1:]) <= 16
                )
                if (valid_key or valid_pot) and isinstance(value, dict):
                    profile.keys[identifier] = Action.from_dict(value)

        raw_modes = data.get("encoder_modes", {})
        if isinstance(raw_modes, dict):
            for identifier, mode in raw_modes.items():
                if str(identifier).isdigit() and mode in {
                    "volume", "microphone", "brightness"
                }:
                    profile.encoder_modes[str(identifier)] = str(mode)

        raw_chords = data.get("chords", {})
        if isinstance(raw_chords, dict):
            for raw_keys, raw_action in raw_chords.items():
                identifiers = tuple(str(raw_keys).split("+"))
                if (
                    len(identifiers) in {2, 3}
                    and len(set(identifiers)) == len(identifiers)
                    and all(item.isdigit() and 1 <= int(item) <= 64 for item in identifiers)
                    and isinstance(raw_action, dict)
                ):
                    key = "+".join(sorted(identifiers, key=int))
                    profile.chords[key] = Action.from_dict(raw_action)

        raw_rgb = data.get("rgb")
        if isinstance(raw_rgb, dict):
            profile.rgb = RgbSettings.from_dict(raw_rgb)

        return profile
