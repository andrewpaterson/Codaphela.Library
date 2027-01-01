# Plants

[`CMeshPlant`] is the generator of a plant that isn't a tree: grass, reeds, a fern, a palm. It's a
[generator](generators.md) as the tree is, with a slot each for its stems, leaves, petals and flowers' centres
([What all greenery shares](wood.md#what-all-greenery-shares)).

Nothing in it is grown. Each stem is a curve and each leaf's place on it a formula, so it takes a few milliseconds and
has no age.

## Stems

A plant is some stems, from one to 400. They're spread evenly over a circle and lean out from its middle, those further
out leaning more. A plant of one stem has it in the middle.

A stem is part of a circle, in the upright plane it leans in ([`SMeshPlantStem::GetPlace`]). It starts at its lean and
goes over by its bend by its end. It's made as a tube, as a tree's thin branches are ([`CMeshWood`]), and is thinner
towards its end by its taper.

A stem may have no height. Then no tube is made, and its leaves are straight from the ground:

- One stem of no height, with many leaves, is a fern.
- Many stems of no height, with a leaf each, are a tuft of grass. A field of grass isn't one plant.

Everything is measured in the plant's size, one setting. So a larger plant is the same one, larger.

What's random about a stem is by its number. A plant given more stems keeps those it had, where they were.

## Leaves

Leaves are the tree's ([Leaves](leaves.md)), with the same settings for their shape
and their limit of faces ([`MESH_LEAF_PARAMETERS`]). They're at joints up the stem, from one share of its height to another:

- So many are at each joint, evenly round it. One is leaves by turns, and two is pairs.
- Each joint is turned from the last. 137.5 degrees puts no leaf straight over another for many joints.
- The angle they lean out at, and their size, go from the lowest joint's to the top one's. New leaves at the top of a
  plant stand up and are small.

A fern's frond and a palm's are one leaf each, of many leaflets. A palm's leaves all come from the last of its stem,
which is its trunk.

A leaf's face is up, and turned a little towards its stem. So an upright blade curls outwards.

They have a limit of faces, as the tree's do ([`CMeshLeaves::ShareKept`]), and past it there are fewer and larger ones.

## Flowers

A stem may have [flowers](leaves.md#flowers). One alone is at the stem's end and goes on from it, as a daisy's. With
more, the top one is there and the rest are down the stem from it, leaning out all round, larger the lower they are, as
a foxglove's.

Each is on a stalk, a tube of the stem's material. On a stem of no height the stalk is from the ground. A flower that's
left out, as there'd be too many faces, has no stalk.

## Kinds

The generator's presets are 28 kinds ([`PlantKinds.h`]), each an [`SPlantSpecies`] as a tree's species is. 24 of them
are species, with a Latin name, a habitat and a height. The grass, the fern, the leafy plant and the palm are general
ones and have none of them. They were set by looking at the plants they make, the species beside photographs. With seed
1, the faces counted once and not for a leaf's other side:

| Kind | Height | Spread | Faces |
|---|---|---|---|
| Grass | 0.23 | 0.45 | 1,120 |
| Reeds | 2 | 1 | 15,744 |
| Fern | 0.35 | 0.7 | 1,106 |
| Leafy | 0.46 | 0.33 | 528 |
| Palm | 4.8 | 2.6 | 2,752 |
| Daisy | 0.35 | 0.2 | 2,754 |
| Foxglove | 1.2 | 0.46 | 5,216 |
| Rose | 0.81 | 0.95 | 16,894 |
| Coconut palm | 5.9 | 2.6 | 3,072 |
| Date palm | 5.3 | 2.1 | 6,022 |
| Lavender | 0.52 | 0.5 | 66,000 |
| Hydrangea | 0.78 | 0.86 | 92,716 |
| King protea | 1.2 | 0.97 | 8,272 |
| Pampas grass | 2.8 | 1.8 | 109,928 |
| Moso bamboo | 5.1 | 3.3 | 54,604 |
| Wheat | 0.97 | 0.48 | 44,380 |
| Fountain grass | 0.68 | 0.9 | 76,728 |
| Papyrus | 2.4 | 1.5 | 34,960 |
| Blue fescue | 0.18 | 0.35 | 4,800 |
| Maize | 2.3 | 0.88 | 1,022 |
| Red grass | 1.1 | 0.73 | 40,480 |
| Spinifex | 1.1 | 0.81 | 35,640 |
| Feather grass | 1.1 | 0.62 | 39,760 |
| Kentucky bluegrass | 0.07 | 0.3 | 55,200 |
| Bermuda grass | 0.22 | 0.34 | 59,800 |
| St Augustine grass | 0.15 | 0.36 | 20,100 |
| Rubber plant | 1.7 | 0.54 | 346 |
| Boston fern | 0.36 | 0.82 | 4,678 |

The species' habitats and heights, as [the trees'](wood.md#species) are. The wheat's and the foxglove's heights are from
the Royal Horticultural Society, the maize's from dimensions.com, and the daisy's and the St Augustine grass's are
estimates. A lawn grass's is of a lawn that's kept short:

| Species | Latin name | Height | From | Climate | Ground |
|---|---|---|---|---|---|
| Reeds | *Phragmites australis* | 4 m | Most of the world | Temperate to tropical, in full sun | Wetland, in water as deep as a metre |
| Daisy | *Leucanthemum vulgare* | 0.6 m | Europe and western Asia | Temperate, in full sun | Meadows and roadsides, on most soils |
| Foxglove | *Digitalis purpurea* | 1.5 m | Western Europe and north Africa | Temperate, in part sun to deep shade | Acid soil, in open woods, heaths and rocky slopes |
| Rose | *Rosa chinensis* | 1.5 m | South-western China | Warm temperate, in full sun | Thickets, on soil that drains well |
| Coconut palm | *Cocos nucifera* | 22 m | South-east Asia, New Guinea and the south-west Pacific | Tropical, humid and sunny | Sandy shores, and it bears salt |
| Date palm | *Phoenix dactylifera* | 22 m | The Gulf States and Iraq to Pakistan and India | Hot desert, with little rain | Deep sandy alkaline soil with water under it, as in an oasis |
| Lavender | *Lavandula angustifolia* | 1.5 m | The Mediterranean | Wet winters and hot dry summers, in full sun | Dry soil that drains well, neutral to limy |
| Hydrangea | *Hydrangea macrophylla* | 3 m | Japan | Mild and moist, by the sea or in part shade | Moist soil, and its flowers are blue where that is acid |
| King protea | *Protea cynaroides* | 1 m | The Cape of South Africa | Dry summers and wet winters, with fires it grows again after | Fynbos, on poor acid sandy soil |
| Pampas grass | *Cortaderia selloana* | 3 m | Southern South America, with the Pampas | Temperate to subtropical, in full sun | Moist ground, mostly along rivers |
| Moso bamboo | *Phyllostachys edulis* | 21 m | China and Taiwan | Warm temperate to subtropical, with plenty of rain | Hill slopes, on deep moist soil |
| Wheat | *Triticum aestivum* | 1.2 m | Only farms, and first south of the Caucasus | Temperate, with a dry end to its summer | Ploughed loam that drains well |
| Fountain grass | *Cenchrus setaceus* | 0.9 m | East and tropical Africa and south-west Asia | Hot and dry, in full sun | Open scrub |
| Papyrus | *Cyperus papyrus* | 4.5 m | Africa | Tropical to subtropical, in full sun | Swamps, and the shallow edges of lakes and rivers |
| Blue fescue | *Festuca glauca* | 0.22 m | France, Italy, Spain and Switzerland | Dry and sunny | Poor soil that drains well |
| Maize | *Zea mays* | 2.6 m | Only farms, and first in southern Mexico | Warm, without frost, in full sun | Rich moist soil that drains well |
| Red grass | *Themeda triandra* | 1.1 m | Africa, Asia and Australia | Temperate to tropical, and it bears drought | Grassland and open woodland, on sand to heavy clay |
| Spinifex | *Triodia scariosa* | 1.5 m | Mainland Australia | Dry, with 200 to 400 mm of rain a year | Sandy soil, under mallee or in open hummock grassland |
| Feather grass | *Stipa pennata* | 0.75 m | Hungary and Slovakia to Mongolia | Dry | Steppe, on sandy ground |
| Kentucky bluegrass | *Poa pratensis* | 0.09 m | Europe, north Asia and the mountains of north-west Africa | Cool and moist | Meadows and lawns, on fertile soil that drains well |
| Bermuda grass | *Cynodon dactylon* | 0.15 m | Europe, Africa, Asia and Australia | Warm to tropical, in full sun, and brown in a cold or dry season | Lawns and bare ground, with roots to 2 m for a drought |
| St Augustine grass | *Stenotaphrum secundatum* | 0.15 m | Both sides of the Atlantic Ocean | Tropical to subtropical | Most soils, from acid to limy, and warm lawns |
| Rubber plant | *Ficus elastica* | 30 m | Nepal to south-west China, Java and Sumatra | Wet tropical, and it bears shade while it's young | Rainforest, often in the fork of another tree at first |
| Boston fern | *Nephrolepis exaltata* | 0.9 m | Florida, the West Indies and Mexico to South America | Tropical to subtropical and humid, in part shade | Damp forests and swamps, on the ground or on a trunk |

The rubber plant is a young one, as it's kept in a pot, though its height is a grown tree's.

A grass with a plume has its blades round the foot of each stem and many small flowers up its end, without stalks. A
hydrangea's ball is many small flowers on stalks of one length. A lawn grass is a round patch, with as many short
stems as there may be spread over it. It has no runners.

Choosing one keeps the seed and the leaves' and flowers' limits.

Each says how much light it needs ([`SPlantNeeds`]). The generator has no use for that. It's for something that places
plants.

## Not done

- A plant has no use for what's about it, as a tree has. Its stems go through what's in their way.
- The tip of a leaf that curls far enough goes under the ground.
- A stem has no branches.
- A fern's leaflets are plain blades, where a real one's are often divided again.

Its tests are `TestProceduralLib/TestMeshPlant.cpp`; `PLANT_REPORT` prints what each kind measures.
