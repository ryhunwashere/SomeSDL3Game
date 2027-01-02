# Level Timeline Scripts

Levels are data-driven YML files in `asset/levels/`. A script is a sequence of **phases**; each phase has a local timeline of **cues** and an end condition (`until`).

- **Debug builds** read scripts directly from `asset/levels/`; saving a file validates it and restarts the level (invalid edits are logged and ignored).
- **Release builds** embed the scripts at compile time. Scripts are validated during the build with the same parser the game uses.

## Structure

```yaml
meta:                          # optional
  background: nareko           # texture name
  music: level1_music          # audio name

types:                         # named enemy definitions
  fairy:
    sprite: enemy1_sprite      # texture name
    hp: 3                      # optional, default 1

phases:
  - id: wave1                  # optional, default "phase_N"
    worldPaused: false         # optional; freezes enemies/bullets, timeline keeps running
    bossBar:                   # optional boss health bar for this phase
      target: boss             # enemy id
      hp: 600                  # HP restored to the target at phase start
      time: 40                 # time limit in seconds
    cues:
      - at: 0.5                # seconds since phase start
        spawn: [...]           # spawn enemies (see below)
      - at: 2.0                # or target an existing enemy with actions
        target: boss
        actions: [...]
    until:                     # any-of; required on every phase except the last
      - time: 20               # phase-local timeout
      - enemiesCleared: true   # all cues fired and no enemies remain
      - signal: dialogue_done  # named signal was raised
      - bossHpZero: boss       # target enemy HP reached 0
    onEnd:                     # optional cleanup when the phase ends
      clearBullets: true
      clearEnemies: true       # persistent enemies (persist: true) are kept
```

The **last phase** may omit `until`; it then ends automatically once all its cues have fired and no enemies remain.

A cue has either `spawn` or `target` + `actions`, not both.

### Spawn entry

```yaml
- type: fairy              # required, must exist in types
  position: [250, 100]     # required, top-left in viewport coordinates (800x1000)
  id: boss                 # optional, allows later cues/conditions to reference it
  persist: true            # optional; survives phase cleanup
  delay: 0.5               # optional; prepends a wait before its actions
  actions: [...]           # optional action sequence
```

### Actions

Each action is a single-key map, executed sequentially per enemy.

| Action | Fields | Description |
| --- | --- | --- |
| `wait: 0.5` | seconds | Wait before continuing. |
| `moveTo: {to: [x, y], duration: 1.0}` | target, seconds | Linear movement to a point. |
| `moveToPlayer: {mode: linear, duration: 1.0}` | `mode`, `duration` | Moves toward the player's position sampled once when the action starts, reaching it over `duration` seconds. |
| `moveToPlayer: {mode: homing, speed: 150, timeout: 3.0}` | `mode`, `speed`, `timeout` | Continuously moves toward the player's current position at `speed` px/s until `timeout` seconds elapse or the enemy is killed. |
| `shoot: {...}` | `count`, `spread`, `aim`, `angle`, `speed`, `timeAlive`, `times`, `interval` | Fires `times` volleys of `count` bullets in a fan of `spread` degrees centered on `angle` (90 = down), `interval` seconds apart. Defaults: count 1, spread 0, aim `fixed`, angle 90 (0 when `aim: player`), speed 200, timeAlive 5, times 1, interval 0.2. With `aim: player`, each volley aims at the player's current position; `angle` cannot be used together with it. |
| `despawn: {}` | — | Removes the enemy. |
| `emit: name` | signal name | Raises a signal immediately. |
| `waitSignal: name` | signal name | Blocks until the signal is raised (set by code or `emit`). |
| `dialogue: name` | dialogue name | Alias for `waitSignal: <name>_done`. |

Multiple cues can target the same enemy; their action sequences run concurrently (e.g. one cue moves the boss while another makes it shoot).

## Example

```yaml
meta:
  background: nareko
  music: level1_music

types:
  fairy:
    sprite: enemy1_sprite
    hp: 3

phases:
  - id: wave1
    cues:
      - at: 0.5
        spawn:
          - type: fairy
            position: [250, 100]
            actions:
              - moveTo: { to: [250, 260], duration: 1.2 }
              - shoot: { count: 5, spread: 60, angle: 90, speed: 180, timeAlive: 4.0, times: 3, interval: 0.35 }
              - wait: 1.5
              - moveTo: { to: [250, 1150], duration: 2.5 }
              - despawn: {}
          - type: fairy
            position: [550, 100]
            delay: 0.35
            actions:
              - moveTo: { to: [550, 300], duration: 1.2 }
              - shoot: { count: 5, spread: 60, angle: 90, speed: 180, timeAlive: 4.0, times: 3, interval: 0.35 }
              - wait: 1.5
              - moveTo: { to: [550, 1150], duration: 2.5 }
              - despawn: {}
    until:
      - enemiesCleared: true

  - id: wave2
    cues:
      - at: 0.5
        spawn:
          - type: fairy
            position: [200, 100]
            actions:
              - moveTo: { to: [320, 280], duration: 1.0 }
              - shoot: { count: 7, spread: 80, angle: 90, speed: 200, timeAlive: 4.0, times: 2, interval: 0.5 }
              - wait: 1.0
              - moveTo: { to: [200, 1150], duration: 2.5 }
              - despawn: {}
```
