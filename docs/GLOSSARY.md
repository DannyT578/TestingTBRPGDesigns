# Glossary

One or two lines per term. **Bold links** go to the learning note that explains it properly.

## Unreal basics
- **Actor:** anything that can be placed or spawned in a level (has a transform). Characters, lights, triggers.
- **Component:** a reusable piece attached to an actor (mesh, collision, movement, our ASC).
- **Pawn / Character:** an actor a Controller can possess. `ACharacter` adds a capsule, skeletal mesh and walking movement.
- **Controller / PlayerController:** the "brain" that possesses a pawn. It receives input for a player, or runs AI.
- **GameMode:** server-side rules object for a level: which pawn/controller classes to use, match flow. Set per level or globally in Project Settings → Maps & Modes.
- **Level / Map (`.umap`):** a world file. **World Partition / One File Per Actor:** each placed actor is saved as its own file under `__ExternalActors__`.
- **Blueprint:** visual-scripting subclass of a C++ class. "C++ defines what is possible, Blueprint decides what happens."
- **Data Asset (`UDataAsset`) / DataTable:** content-as-data. A Data Asset is one typed object. A DataTable is rows of a struct, often imported from CSV.
- **UPROPERTY / UFUNCTION / UCLASS:** macros that expose C++ to the reflection system (editor, Blueprints, serialization). `EditDefaultsOnly` = tunable in the class defaults.
- **Module / Plugin / Build.cs:** a module is one compiled unit. A plugin packages modules and content. `Build.cs` lists a module's dependencies. See [work log M0.2](_worklog/2026-11-25_02_cpp-gas-setup.md).
- **UBT (UnrealBuildTool) / Live Coding:** UBT is the build system. Live Coding patches code into a running editor but can't add modules or plugins.
- **Asset Registry:** the editor's index of all assets and their references, queryable without loading them.
- **Redirector:** a stub left behind when an asset is moved, pointing old references to the new path.
- **Enhanced Input:** UE5's input system: *Input Actions* (what: "Jump", "Parry") mapped by *Input Mapping Contexts* (how: keys/buttons), with triggers and modifiers. **[Learning note](learning/Gameplay_Framework_and_Enhanced_Input.md)**
- **Primary Data Asset:** a typed content object in its own asset file, referenced directly by other assets and findable by the Asset Manager. **[Learning note](learning/Data_Assets_vs_DataTables.md)**
- **Data validation (`IsDataValid`):** an asset checks itself on save or via **Tools → Validate Data...**.
- **Subsystem (World / GameInstance / LocalPlayer / Engine):** an engine-created singleton per scope, with no placing needed. **[Learning note](learning/Subsystems_and_Developer_Settings.md)**
- **Developer Settings:** a C++ class whose config properties get a Project Settings page and an `.ini` file.
- **OnConstruction:** an actor callback that runs whenever the actor is placed or edited in the editor (and at spawn). Used for editor previews.
- **Overlap vs Block:** collision responses. Overlap reports contact without stopping movement (triggers); Block stops it (walls).
- **World Settings → GameMode Override:** the per-level GameMode, which beats the project default.
- **UMG:** Unreal's UI framework (widgets, `WBP_` assets), built on Slate.

## Animation
- **Skeleton / Skeletal Mesh:** the bone hierarchy, and the mesh skinned to it. Animations play on a skeleton.
- **Animation Sequence:** one clip. **Montage (`AM_`):** a playable wrapper around clips with sections, slots and notifies, played from code.
- **AnimNotify / AnimNotifyState:** events placed on an animation timeline. A Notify is a single frame. A NotifyState has a begin and end, and is resizable. Our parry windows are NotifyStates.
- **Retargeting:** playing animations made for one skeleton on another.
- **Control Rig / Sequencer:** in-engine rigging/animation authoring and the cinematic timeline. Used to author the beast's missing animations.
- **Single-node playback:** `PlayAnimation` on a skeletal mesh plays one clip with no Anim Blueprint. Simple, but it can't layer clips or play additive ones.
- **Additive animation:** a clip that stores an *offset* from a reference pose (e.g. "lean back 20°") instead of a full pose. It is added on top of another clip with a weight. Paragon hit reactions are additive. See [0006](decisions/0006-clip-anim-instance.md).
- **Anim Instance / Animation Blueprint:** the object that decides a mesh's pose each frame. An Animation Blueprint is a Blueprint anim instance with a visual anim graph. `USGClipAnimInstance` is a native C++ one with no graph.
- **Anim Instance Proxy:** the worker-thread half of an anim instance. The game thread posts requests; the proxy updates time and evaluates the pose off the game thread.

## Gameplay Ability System. See the **[GAS Guide](learning/GAS_Guide.md)**
- **ASC (AbilitySystemComponent):** the component that owns abilities, effects, attributes and tags for one actor.
- **AttributeSet / Attribute:** C++ class of float stats. Each has a base and a current value.
- **GameplayAbility (GA):** one action with a lifecycle, costs, cooldowns and tag requirements.
- **GameplayEffect (GE):** data asset that changes attributes and tags. Instant, HasDuration or Infinite.
- **Modifier / Execution Calculation / SetByCaller:** the three ways a GE computes its change: simple math, a C++ formula, or a value supplied at runtime.
- **GameplayTag:** hierarchical name (`State.PerfectDefense`) used as state, filter and event id.
- **GameplayCue:** cosmetic-only reaction (VFX/SFX) triggered by a `GameplayCue.*` tag.
- **GameplayEvent:** tag plus payload sent to an ASC. Abilities can wait for, or be triggered by, events.
- **AbilityTask:** async step inside an ability (`PlayMontageAndWait`, `WaitGameplayEvent`).
- **Spec (`FGameplayAbilitySpec`, `FGameplayEffectSpec`):** a runtime instance of an ability or effect definition, with level and runtime data.

## VFX
- **Niagara:** UE's current particle/VFX system (`NS_` assets).
- **Cascade:** legacy particle system (`ParticleSystem`, `P_` assets). Still renders, no longer developed. Paragon FX use it.
- **Decal:** a material projected onto surfaces (the beast's shadow pools: `M_SG_ShadowPool`, a *deferred decal* material).
- **Overlay material:** a second material drawn over a whole mesh on top of its own materials (`SetOverlayMaterial`). The beast's shadow blend uses one, so the pack materials stay untouched.
- **Translucent / Unlit:** a material blend mode that lets what's behind show through (with an Opacity input), and a shading model that ignores lighting (colour = Emissive).
- **Custom node (HLSL):** a material node holding hand-written shader code. Our transition and shadow materials are each one Custom node plus parameters.
- **Material Instance Dynamic (MID):** a runtime copy of a material whose parameters code can change every frame (shatter progress, shadow line height, shadow pool opacity).
- **Spline / Spline mesh:** a `USplineComponent` is a smooth curve through points. A `USplineMeshComponent` bends a static mesh along one segment of it. (The first beast tether used 10 bent cylinders; it was replaced by a decal on 2026-11-27.)
- **Niagara data interface (Spline DI):** how a Niagara system reads outside data. The Dynamic Spline FX systems read a spline component (by default the one they're attached to) and move particles along it.
- **Post-process material / Post Process Volume:** a material applied to the whole rendered image. The shatter transition is one, on an unbound (whole-world) volume.

## Combat feel and UI (M4)
- **Tickable World Subsystem (`UTickableWorldSubsystem`):** a World Subsystem that also gets a `Tick(DeltaTime)` every frame. The battle subsystem uses it only to run the aim ring.
- **`CustomTimeDilation`:** a per-actor time multiplier (1 = normal). It slows that actor's tick, animation and movement without touching world timers.
- **`NativePaint`:** a `UUserWidget` override for drawing with raw Slate draw calls (lines, text, boxes). The greybox HUD draws the aim ring and target chevron this way.
- **Gameplay event payload (`FGameplayEventData`):** the data sent with a gameplay event: `Target`, `EventMagnitude` (a float), `InstigatorTags`, and more. The aim ring's result reaches the attack ability through it.

## Project terms
- **Combat unit:** hero + beast as one GAS entity (one ASC).
- **Aim ring:** the hold-and-release timing input on player attacks. Grades Perfect / Good / Miss. See [Aim Ring](systems/Aim_Ring.md).
- **Hitstop:** freezing the attacker and victim for a few hundredths of a second at impact, so a hit feels heavy. Done with `AActor::CustomTimeDilation`.
- **Reaction window:** a timed span on an enemy montage during which the player can react (parry today).
- **Perfect Defense:** parrying every hit of a multi-hit attack. Grants a doubled next turn (one extra action) and bonus Spirit. State tag `State.PerfectDefense`.
- **Reaction handler:** the class that defines one reaction type (`USGParryHandler` for `Reaction.Parry`). Lives on the defender's `USGReactionComponent`.
- **Montage slot:** a named channel (`DefaultSlot`) a montage plays in. An Anim Blueprint's Slot node (or our clip player) blends it over the base pose. Montage notifies only fire while their slot is evaluated.
- **Commandlet:** editor code run headless from the command line (`UnrealEditor-Cmd -run=Name`). Ours builds the combat montages.
- **Spirit (Spirit Reserve, SR):** a meter filled by parries and spent on Spirit Specials and some Beast Skills.
- **Enemy definition / Formation / Encounter:** what an enemy *is* / *who* you fight (with levels) / *where* you meet them and what you *see*. See [Encounters & Formations](systems/Encounters_and_Formations.md).
- **Play mode:** Exploration or Battle. Decides which input contexts the player controller has active.
- **Stage:** a small battle level (`/Game/_SG/Maps/Stages/`) streamed in as a *level instance* far from the exploration space while the transition covers the screen ([0005](decisions/0005-battle-stages.md)).
- **Arena (`ASGBattleArena`):** the actor inside a stage that marks the hero, enemy and boss spots and holds the battle camera.
- **Loose gameplay tag:** a tag added directly by code (not by an effect), e.g. `State.Dead`. **Native gameplay tag:** a tag declared in C++ (`UE_DEFINE_GAMEPLAY_TAG`), checked at compile time.
- **Summon / dismiss:** the beast rising out of the hero's shadow at battle start, and sinking back at the end or when the hero falls. See [Beast](systems/Beast.md).
- **Shadow link:** the long shadow on the floor from the hero's feet to the beast's shadow pool. It stretches when the beast leaps. (Earlier called the shadow tether, when it was a cord through the air.)
