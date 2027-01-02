# Agents of Doom: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. The Agents of Dread are its fifth level, with the same glove.

| What | Where in RAC3 |
|---|---|
| The glove each tick | `agents_glove_update` |
| Where it would land | `agents_marker_draw`, `agents_landing_marker_draw` |
| The pod | `agent_pod_spawn`, `agent_pod_update`, `agent_pod_open` |
| An agent | `agent_spawn`, `agent_update`, `agent_tick`, `agent_end` |
| How it walks | `walker_step`, `agent_path_find`, `agent_take_goal_if_clear`, `agent_drop_check` |
| The places beside the hero | `hero_slots_update` |
| Bullets and rockets | `enemy_bullet_update`, `small_missile_spawn`, `small_missile_flight` |
| How V2 to V4 and V5 end | `agent_comet_spawn`, `agent_comet_update`; `dread_blast_spawn`, `dread_blast_update`, `dread_blast_draw` |

## What it does
1. **Fire throws a pod.** A mark on the ground shows where it comes down. Ratchet swings his arm first, and the pod leaves his hand a third of a second after the press.
2. **Four agents come out** where it lands. They follow him, and wander, look around and turn somersaults near him when they have nothing to do.
3. **They run at enemies** and blow up within two units of one. Each picks another enemy where there are enough. They go around walls and leap over gaps.
4. **V2 to V4 shoot** bullets at what they see, and turn into a comet as they end.
5. **V4 and V5 fly.** A throw first fills four places beside him with one agent each, for a single round. They hover there and shoot until the rounds
   they share run out, then come down and walk. With no place free it throws a pod.
6. **V5's fire rockets** that find their way, and blow up with a ring, a column and a cap of fire that hurts out to 8 units.
7. Eight can be out at once. Then, and without a round, the glove clicks.

## RAC2's side
- RAC2's own Bomb Glove throws the same way: a mark each tick, `start_equipped_item_animation`, the throw 20 ticks later, then `cancel_hero_item_animation`. So the hand
  and the swing of the arm are the Bomb Glove's (item 12).
- The framework lends only the looks of the Lancer and the Gravity Bomb (`ProxyBackend::valid_presentation`), and refuses a weapon that asks for another.
- How he holds and uses an item comes from its row (`WeaponRow`): `matrix_slot` (`update_hero_item_mobys`), `hold_type` and `fire_anim`, `fire_anim_arms`,
  `fire_anim_arms_crouch` and `firing_held` (`start_equipped_item_animation`). The framework's weapons share item 33's, a copy of the look's that it makes anew each time. So
  the mod copies these from the Bomb Glove's row to that one.
- `lancer_update` ends a shot's pose after 10 ticks, so the mod holds it for the 20 that the swing takes.
