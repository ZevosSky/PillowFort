# Particle extension labs

You have a fountain. Here is what you can build on it next, and what each of these things
teaches you. Chapters [52](52-Wind-Fields-And-Vorticles.md), [54](54-Shaping-A-Particle-Effect.md) and [55](55-Sorted-Smoke.md) build some of them with you. The five
labs below you build on your own: each says what you make, where it goes, what is hard about
it, and how you can tell that it works. The guide has no solution for them.

Take one lab at a time, on a branch of its own. Then the plain fountain is always there to
compare with.

**You can begin** with the finished program, or with your own from Chapter 21.

<details>
<summary>What is different in your own program from Chapter 21</summary>

- The whole simulate pass is in `ParticleSimulate.comp.glsl`. Chapter 52 moves its body into
  `ParticleSimulateBody.glsl`, and two shaders include that.
- If you left out the exercise in section 9, the fountain is drawn with
  `Particle.frag.glsl`. Then the fragment stage has no push constant, and the particles' set
  has no binding 5.
- `ParticleSimulation` has places that nobody uses: the numbers at the bytes 84, 88 and 92,
  and `emitterPosition.w`. Chapter 52 takes 84 and 88, and Chapter 54 takes 92 and `w`. If
  you still want to do those two, leave them free. (In the finished program all of them are
  taken. There the struct can grow by 32 bytes: Vulkan promises 128 for push constants, and
  it has 96.)
- There is no sort. Lab 5 needs Chapter 55 first.

</details>

**Four things hold for every lab:**

- The particles are there once. What the CPU writes in every frame is there once for each
  frame in flight, and it is written after the wait for that frame's fence (Chapter 21,
  section 1).
- The compute passes use five storage buffers, and Vulkan promises only four.
  `CreateDescriptors` looks for five. If you add a sixth, it has to look for six.
- A new pass needs its barriers. Write them by hand, or let the pass declare what it reads
  and writes, as in [Chapter 57](57-The-Frame-Declared.md).
- The sea's spray in Chapter 31 uses some of the same shaders: the reset, simulate and end
  passes, `Particle.vert.glsl` and `Particle.frag.glsl`. What you change there, you change
  for the spray as well.

## Choose by mechanism

Two effects that look alike can need very different things underneath. So choose by what you
want to learn.

| You want | What is new in it | Where |
| --- | --- | --- |
| A disc, a ball or a box | Births that are even over an area or a volume | [Chapter 54, section 2](54-Shaping-A-Particle-Effect.md#2-births-on-a-shape) builds them. [Lab 1](#lab-1--emit-over-an-area) goes on |
| Several fountains | They share one pool, and somebody has to go short | [Lab 2](#lab-2--several-emitters-share-one-bounded-pool) |
| Sizes, colors and a glow that follow curves | A curve over the life of a particle, in an image | [Chapter 54, sections 5 and 6](ShapingAParticleEffectLook.md#5-curves-baked-into-an-image) |
| Forces that differ from place to place | A force belongs between gravity and the step of the place. Give it a unit, and try it at two frame rates | [Chapter 52](52-Wind-Fields-And-Vorticles.md) does it with wind |
| Pictures in place of round dots | Many small pictures in one image, and which one to show | Chapter 55, [section 5](SortedSmokeFlipbook.md#5-a-flipbook-baked-in-compute) builds it. [Lab 3](#lab-3--change-the-lifetime-shape-then-add-a-flipbook) goes on |
| Squares that do not face you, or another order | How a square stands in the world, and what you sort by | [Lab 5](#lab-5--face-another-way-or-order-by-age) |
| Trails | A memory for each spark | [Lab 4](#lab-4--separate-trail-history-from-collision-geometry) |
| Sparks that bounce off things | What the shader can know of the scene | [Lab 4](#lab-4--separate-trail-history-from-collision-geometry) |
| One wind for a whole meadow | One field that thousands of plants read | [Larger continuations](#larger-continuations) |

Three more need the winds of Chapter 52, and stand [there](52-Wind-Fields-And-Vorticles.md#4-choose-the-next-extension-by-its-hidden-mechanism).

## Lab 1 — emit over an area

[Chapter 54, section 2](54-Shaping-A-Particle-Effect.md#2-births-on-a-shape) builds a disc, a ball, the skin of a sphere, and a box. The disc
always lies flat.

**You build** a disc that can face any way, and then births on the surface of a mesh.

**Where it goes:** the emit pass, and the numbers that it gets. For the mesh, Chapter 21's
[Where to go from here](21-GPU-Particles.md#where-to-go-from-here) has the recipe: choose a triangle, then a point inside of it.

**What is hard about it.** A direction is not enough. A disc needs two more, which lie *in*
it, at right angles to each other. And a mesh needs a table, so that a large triangle is
chosen more often than a small one.

**It works when** a quarter of all births lies within half of the radius, however the disc
is turned, and none lies outside. Turned flat again, every dot is born where it was born
before.

**Work it out:** which passes do you have to change besides emit?

<details>
<summary>Check your answer</summary>

None. Begin counts births, simulate moves whatever is there, and the lists only know numbers
of slots. None of them asks where a particle was born.

</details>

## Lab 2 — several emitters share one bounded pool

**You build** a campfire: a flame, and embers that fly farther. Those are two fountains at
two places, each with its own rate, and both take their slots from the one pool.

**Where it goes:** the CPU says how many each of them wants (`EmissionSchedule` and
`RecordStep` in the finished program, the beginning of `RecordCompute` in yours).
`ParticleBegin.comp.glsl` hands out the free slots. `ParticleEmit.comp.glsl` finds out whose
birth it is.

**Work it out:** why is it not enough to run the begin pass twice, once for each fountain?

<details>
<summary>Check your answer</summary>

It writes how many are born, how many are simulated, and that the other alive list is empty.
The second run would write over all of that, with the numbers of the second fountain only.
So one run has to decide for both.

</details>

So begin goes through the fountains one after the other, and gives each what is still there:

```text
left  = deadCount
first = 0
for each fountain:
    gets  = min(wants, left)
    note  (first, gets)
    first = first + gets
    left  = left - gets
emitCount = first
```

Emit still has one invocation for each birth. It looks for the note into whose range its own
number falls.

**Work it out:** six slots are free. The flame wants 4, and the embers want 5. How many does
each get? Whose birth is invocation 4, and which of its births is it?

<details>
<summary>Check your answer</summary>

4 and 2. The flame has the invocations 0 to 3, and the embers have 4 and 5. So invocation 4
is the first ember.

</details>

**What is hard about it:**

- **Who goes short?** With this loop it is always the last one. That may be right for a
  campfire. Or let them take turns.
- **Where do the notes go?** A buffer of their own would be the sixth. But
  `ParticleIndirect` can grow. Its three commands take 40 bytes. Let eight notes of 16 bytes
  begin at byte 48. Then it has 176 bytes, the commands stay where they are, and only the
  assert has to follow. If you write the barriers by hand, the one behind begin already
  covers storage reads. If your passes declare what they use (Chapter 57), "emit" has to name
  this buffer a second time, with `uses::ComputeRead`.
- **Each needs a remainder of its own**, as `m_emitCarry` is today: the part of a birth that
  is left over in each frame.
- **Random numbers.** Today the seed is the number of the invocation, and the frame. Now the
  embers' numbers depend on how many births the flame gets, so whoever changes the flame
  changes every ember. If you do not want that, give each fountain a number of its own, and
  let it count its births. Let the CPU count, and let every *wanted* birth take a number,
  also one that gets no slot. Otherwise you have to wait for the answer of the graphics
  card, and that is two frames late.

**It works when** both burn, and one can be switched off without a change in the other. With
a small pool `Alive` and `Free` are still the whole pool together. With both rates at 0
those that live fly on.

## Lab 3 — change the lifetime shape, then add a flipbook

Chapter 54, [sections 5 and 6](ShapingAParticleEffectLook.md#5-curves-baked-into-an-image), builds the curves, and Chapter 55, [section 5](SortedSmokeFlipbook.md#5-a-flipbook-baked-in-compute), a flipbook of smoke.

**You build** a flipbook of your own, for flames or leaves. Or you go on with the curves.
They are straight lines between a few keys. A soft one, or one that somebody paints, changes
only how their image is filled.

**Where it goes:** a compute pass that paints the pictures once, when the demo starts, and
the fragment shader that shows them.

**What is hard about it:**

- **The neighbour.** A filtered read at the edge of one picture takes a little of the next
  one. So each needs a border with nothing in it.
- **Color times opacity, or not?** Decide it once, and multiply once. If you do it twice you
  get dark rims (Chapter 21, section 5).
- **The last picture.** At the end of its life a particle shows the last one, and nothing
  after it is mixed in.

**It works when** a particle keeps to its own pictures from birth to death, no rim is dark,
and with "Paused" everything stands still.

## Lab 4 — separate trail history from collision geometry

These are two labs. Choose one. Both change how a spark behaves, but they need very
different things.

### A tail for each spark

**You build** a memory: each spark keeps the last places where it was, and lines join them.

**Where it goes:** a buffer beside the pool; the emit pass, where a tail begins; the
simulate pass, after the step, where a place is added; and a new pass and a pipeline that
draw the lines. Put the new lines only into the fountain's own simulate shader, as Chapter
52 does it, or the sea's spray gets tails as well.

**Work it out:** a spark dies, and its slot goes to a new one. What do you see if nobody has
thought of that?

<details>
<summary>Check your answer</summary>

A long line from the place where the old one died to the nozzle. The memory belongs to a
*birth* and not to a slot. So a birth has to begin a new one: set the number of its places
to 0, or give each birth a number of its own and compare.

</details>

**Work it out:** eight places of 16 bytes for each slot. How much memory is that for 65,536
slots, and for 2²⁰? How many lines are there at most?

<details>
<summary>Check your answer</summary>

8.4 MB and 134 MB. Eight places have seven lines between them, so there are up to 458,752
lines, and more than seven million with the whole pool. So not every spark should have a
tail. Say how many may have one, and what happens to the next.

</details>

**It works when** two births that share a slot are never joined, a spark with three places
has two lines, and with "Paused" no tail gets shorter.

### Sparks that bounce off a ball

**You build** one ball in the way of the fountain.

**Where it goes:** the simulate pass, beside the floor. The ball's place and its radius have
to reach the shader: in a small uniform block, or in more push constants.

**Work it out:** the ball has a radius of 10 cm, and a spark flies with 30 m/s at 60 frames
in a second. How far does it get in one frame? What happens if you only ask whether its
*new* place is inside of the ball?

<details>
<summary>Check your answer</summary>

Half a metre. It can be in front of the ball in one frame and behind it in the next, and
never inside. So ask whether the *way* from the old place to the new one meets the ball. Or
say that your balls must be large and your sparks slow.

</details>

**Work it out:** a spark is exactly in the middle of the ball. In which direction do you
push it out?

<details>
<summary>Check your answer</summary>

There is none, and `normalize` of nothing is a NaN. Chapter 52, checkpoint 4 shows what
happens then. Choose any direction.

</details>

**It works when** a spark that flies past is not changed at all, none stays inside, and the
fastest one bounces as well, or you can say from which speed on it does not.

After that come larger things, and each of them knows only a part of the scene. A map of
heights knows no caves. The depth image of the camera knows nothing that the camera does not
see. A field of distances (*signed distance field*: how far it is to the nearest surface,
below 0 inside of it) knows more, and has to be made first.

## Lab 5 — face another way, or order by age

Chapter 55 sorts squares that all face the screen, back to front, by their depth in view
space. Such a square has the *same* depth everywhere. So where two of them overlap, one is
in front of the other over the whole of that place, and the order is exact.

**You build** another way to stand *or* another order, not both. The way to stand is in the
vertex shader: two directions, from which the four corners are made. The order is one number
for each particle, the **key** by which Chapter 55 sorts. The sort itself and its **Check
order** stay as they are.

**Work it out:** which of these squares still have one depth everywhere? Those that lie flat
on the ground, those that turn towards the place of the camera, those that stand upright.

<details>
<summary>Check your answer</summary>

None of them, in general. (Upright ones do, if they all face the same way and you look
neither up nor down.) So each needs another key, or it has none that is exact.

</details>

| It faces | Good for | What is hard about it | The key |
| --- | --- | --- | --- |
| **Along its flight** | sparks, rain: a streak that gets longer with the speed. Its width is at right angles to the flight and to your view | When a streak comes straight at you, that second direction becomes 0. Go over to a plain dot there, or it flickers | None is exact, because a streak lies in many depths. The depth of its middle is the usual one |
| **Upright** | flames that must not lean when you look down | From above you see only its edge. Fade it, or let it face the screen when you look steeply | If all of them face the same way, along your view but level: the distance from your eye, measured in that level direction, the largest first. If each turns towards you, none is exact |
| **To the camera's place** | large clouds close to you, which would swing when you turn your head | They are not parallel, so two can cut through each other, and no order repairs that | None is exact. Take the distance from the camera |
| **Flat** | rings on water, burnt marks on the ground | It has the ground's depth, so Chapter 21's soft fade takes it away. Lift it a little, or switch the fade off | How far its height is from the height of your eye, the largest first. That is exact |
| **To the screen, but by age** | a trail that you see from its front or from its end | It is right only from one side, and from the other it is exactly wrong | The age: oldest first, or youngest first. It does not change when you turn, so nothing pops |

**It works when**

- **Check order** still says yes. It only looks whether the keys are in order, whatever they are.
- With "Paused" two frames are the same.
- You have found the view in which it is hard, and either it is solved there or you can say why not.

## Larger continuations

- **One wind for grass, leaves and cloth.** They can all read Chapter 52's field, and each
  follows it in its own way. For many plants see Chapters [19](19-Instancing-And-Indirect.md), [37](37-Objects-At-A-Distance.md) and [39](39-Plants.md), and
  remember that a plant that bends is larger than its box: culling and shadows must know
  that. Chapter [56](56-Everything-Bends.md) does it for the wind of the whole island.
- **More winds than 16.** Each particle asks each of them. A grid that says which winds
  reach which place helps, but it must not forget one that reaches over an edge.
- **Particles that go with the camera**, such as dust, snow or rain. Who leaves the box on
  one side comes in at the other.
- **An editor for effects, trails and collisions for everything.** Those are systems of
  their own, and larger than this demo.

Back on the renderer route: [22 — Deferred Shading](22-Deferred-Shading.md).
