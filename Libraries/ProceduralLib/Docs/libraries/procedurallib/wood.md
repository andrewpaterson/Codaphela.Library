# Wood

A grown skeleton ([Growth](growth.md)) is points and radii. This is how it becomes a tree's mesh, with bark that runs
along every branch.

- [`CStems`] strings the skeleton's points into stems, and gives a trunk its flare and its roots.
- [`CShapeStems`] is the thick stems as one solid, each branch blended into the one it grows from.
- [`CMeshWood`] makes the mesh: that solid as an isosurface, and a tube round every thinner stem.
- [`CSolidStems`] reads a texture along the stems, so its grain follows them.
- [`CMeshGreenery`] is a [generator](generators.md) that puts wood, [leaves](leaves.md) and flowers together. It's what
  everything green shares.
- [`CMeshGrown`] is one whose wood is grown. It's what a tree and a [climber](climbers.md) share.
- [`CMeshTree`] is the tree.

## Stems

A stem is a line of joints from its foot to its end: a trunk, a root or a branch. A branch's first joint is on the axis
of the stem it's from, with the branch's own radius, so it starts inside. A stem's parent is always before it.

The growth says which way a stem goes on where it forks, so a stem follows that and each side branch starts another.

Two things are added that a skeleton hasn't. A trunk widens towards the ground ([`SStemRoots`]'s `fFlare`), and roots go
out from its foot and down.

## Thick stems are one solid

Each length between two joints is a round one, tapering, with a ball at each end. A stem is the nearest of its lengths.
Stems are blended one after another in their order, each over a share of its own thickness at its foot, so a twig barely
marks a trunk and a limb runs into it smoothly.

The blend is a parabola between the two distances. Where they're equal it's nearer than either by a quarter of how far
the blend reaches. Its slope is always a mix of the two slopes, so blending any number of distances gives one that
changes no faster than a point moves. That makes it a bound, which is what the [mesher](isosurface.md) needs.

The lengths are in a tree of boxes. Only those near a point are asked, since one further than the nearest by more than a
blend reaches can't change it.

## Thin stems are tubes

A solid has to be meshed with cells about as small as its thinnest stem, so every twig in it would make the whole trunk
finer. So the solid is only of stems at least a share of the trunk's thickness (the tree's Solid setting), and the rest
are tubes.

- A tube has a ring of corners at each joint. The rings turn no more than the stem does, so the tube isn't twisted.
- It's closed: flat at its foot, which is inside what it grows from, and to a point at its end.
- A stem that's thick enough only part of the way has a tube from where the solid ends, with a ring as wide.
- A thinner tube has fewer sides, three at least.

The solid and the tubes are separate closed parts of one mesh. They pass through each other where a tube starts.

## Bark

### On the solid

Bark's texture has its grain up and down. [`CSolidStems`] reads a point where it would be if its stem stood upright at
the origin: how far along the stem it is becomes its height, and the way the stem goes is turned to straight up.

Where stems blend, the texture is read on each and what's read is mixed by the shares the solid was. So the grain turns
from the trunk's to the branch's through the join. Each stem reads the texture somewhere of its own, so no two match.

### On the tubes

A tree has thousands of twigs. Unwrapped, each would have a texel or two. They share an image instead, a sheet
([`CMeshSheet`], [Generators](generators.md#sheets)), which has [`MESH_WOOD_STRIPS`] strips of bark, each for tubes
twice as thick as the last.

Once round a tube is once across the strip nearest its thickness. Along the tube the UVs go up the strip and back down,
so they never jump. Which height a tube starts at is by its number, so twigs side by side differ.

The strips are baked from upright tubes of those thicknesses.

## The tree

[`CMeshTree`]'s settings are the growth's, then these:

| Setting | Does |
|---|---|
| Joint length | the tree's scale: longer joints make a larger tree of the same shape |
| Thickness | how thick a twig is, and so everything under it |
| Roots | how many each trunk has |
| Flare | how much wider a trunk is at its foot: 1 is twice as wide |
| Solid | how thick a stem of the solid is at least, a share of the trunk's thickness; 0 for tubes all through |
| Sides | how many sides the thickest tubes have |
| Trees | how many are planted, grown together so that each has what light the others leave |
| Spread | how far from the first the others may stand, in lengths of stem |
| Row apart | how far apart they stand in a row, in lengths of stem; 0 for a stand without rows |
| Clip height | how high they're [clipped](growth.md#clipping) each year, in lengths of stem; 0 for not at all |
| Clip width | how wide, from side to side of one plant |
| Clip taper | how much of the width is gone at the top |
| Clip round | how round the edges are: 1 is as round as there's room for |
| Sun, Sun around, Sun height | the sun's share of the light and where it is ([growth](growth.md#light)) |
| Leaves, Leaf years | how many are round each joint, and how many years' stems have them |
| Leaf size | in joints' lengths, so a larger tree has larger leaves |
| Leaf angle, Leaf droop | how they lie |
| Leaf width to Leaf rows | a [leaf's outline](leaves.md#a-leafs-outline) and how it's bent |
| Leaf faces | how many triangles all the leaves have at most |

It has the four slots that all greenery has ([`EPlantSlot`]): the bark, the leaf, the petal and the flower's centre. It
has a sheet of each one's material ([`EMeshGreenerySheet`]). Only the bark has faces that are of its slot itself, the
solid's. The rest are all of a sheet.

A row is along x with its middle where the tree is, and is how a hedge is planted. About as far apart as one plant goes
out from its trunk, 6 to 10 lengths of stem for the bushes, they grow into each other. Those inside a row have less
light than the two at its ends, so they grow up and across it more than along it. Clipped, they're a hedge with flat
sides, and one plant by itself is a block.

What's grown is kept until a setting of the wood's, the row's or the clipping's changes, or it's given surroundings. So placing a texture on the tree, or giving it another kind
of leaf, doesn't grow it again. Coarse, it's grown the same and is tubes all through, with half as many sides and a
quarter as many leaves.

### What all greenery shares

[`CMeshGreenery`] is the base of the tree, the [climber](climbers.md) and the [plant](plants.md). It has their slots,
sheets and presets, and the order that they're made in: the wood, the leaves, then the flowers. Each says in an
[`SMeshGreenery`] which of its settings are its seed, its sides, its leaves' and its flowers', and does these itself:

- [`CMeshGreenery::Prepare`] is what it does before any of it is made. One that's grown grows.
- [`CMeshGreenery::AddWood`] gives its stems to the wood.
- [`CMeshGreenery::PlaceLeaves`] and [`CMeshGreenery::PlaceFlowers`] say where they go.

A generator's presets are its species. [`GetPlantSpecies`] has them all by their generator ([`EPlantGenerator`]) and
number, and [`FindPlantSpecies`] finds one by its name.

### Species

[`CMeshTree`]'s presets are 57 species ([`TreeSpecies.h`]): the ten it had, 26 from a list of fifty well known trees,
bushes and grasses (2026-12-28), 18 for [Gauteng](#places) (2026-12-29), and three low ones for hedges: Japanese
barberry, num-num and Cape plumbago (2026-12-31). The rest of the fifty are [plants](plants.md#kinds), with six more
grasses. Each is an [`SPlantSpecies`]:

- the settings of its shape that aren't the tree's defaults;
- its needs ([`SPlantNeeds`]), kept apart from its shape: so far how little light a branch lives with, which becomes the
  tree's Shedding;
- its bark and its leaf ([`SSolidBark`], [`SSolidLeaf`]), as numbers that [`MakeSolidBark`] and [`MakeSolidLeaf`] make
  the materials from. A bark is two colours and a form ([`SSolidBarkForm`]), which has a name in the table, as several
  trees share one;
- for one in blossom, its petals and its flowers' centres, where they have any ([`SPlantFlower`]);
- its Latin name, and its habitat ([`SPlantHabitat`]): where it's from, the climate and the ground it grows in;
- how high a typical grown one is, in metres. A generator makes a tree of its own size, so this is for drawing one kind
  to scale with another.

Choosing one leaves the tree's age, its seed, how many trees there are, the sun and the leaves' and blossom's limits as
they were.
The numbers were set by looking at the trees they make beside photographs, and not from measured ones (2026-12-28). For
the ones with a shape that's hard to come by, such as the bare trunk and flat top of an umbrella thorn, a search tried
settings for an outline like the photographs' with four seeds. With each of 16 seeds every species grows on, and none
dies back to a stump. At 12 and 18 years, with seed 1:

| Species | Height | Spread | Branches |
|---|---|---|---|
| Oak | 5.1, 8.2 | 2.2, 3.9 | 232, 1,016 |
| Birch | 5.9, 11.1 | 1.8, 3.3 | 143, 854 |
| Fir | 6.2, 13.6 | 2.1, 4.3 | 186, 1,225 |
| Willow | 5.1, 8.5 | 2.6, 4.4 | 673, 2,604 |
| Box | 1.0, 1.4 | 0.7, 1.1 | 3,135, 8,330 |
| Cherry | 3.8, 6.0 | 1.8, 2.9 | 313, 950 |
| Plane | 6.4, 10.6 | 2.5, 3.5 | 422, 1,227 |
| Poplar | 11.8, 22.2 | 2.0, 2.8 | 1,150, 4,994 |
| Pine | 4.3, 6.8 | 1.6, 1.7 | 403, 598 |
| Ginkgo | 7.4, 13.6 | 2.4, 3.7 | 452, 1,846 |
| Baobab | 2.2, 3.4 | 1.2, 1.7 | 177, 293 |
| Giant sequoia | 9.3, 18.9 | 1.4, 2.7 | 96, 558 |
| Japanese maple | 2.7, 4.2 | 1.9, 2.8 | 360, 835 |
| Sugar maple | 6.2, 10.8 | 2.8, 4.2 | 631, 2,262 |
| Umbrella thorn | 2.6, 3.8 | 1.1, 1.5 | 215, 482 |
| Dragon's blood tree | 2.3, 3.5 | 1.2, 2.0 | 574, 945 |
| Jacaranda | 3.5, 5.4 | 2.0, 2.9 | 239, 640 |
| Italian cypress | 9.9, 18.9 | 1.4, 2.5 | 966, 4,593 |
| Stone pine | 3.1, 4.6 | 1.5, 2.1 | 250, 607 |
| Norway spruce | 11.4, 22.2 | 4.0, 9.3 | 671, 8,082 |
| European beech | 6.0, 9.9 | 3.1, 4.9 | 1,007, 3,808 |
| Horse chestnut | 4.8, 7.7 | 2.6, 4.0 | 558, 2,250 |
| Olive | 2.9, 4.4 | 1.7, 2.5 | 278, 525 |
| Flame tree | 3.6, 5.5 | 2.2, 2.9 | 1,195, 1,658 |
| Monkey puzzle | 3.1, 4.8 | 1.2, 1.6 | 434, 537 |
| River red gum | 4.0, 6.0 | 2.5, 3.4 | 635, 903 |
| Saucer magnolia | 3.0, 4.6 | 1.4, 2.3 | 250, 634 |
| Cedar of Lebanon | 4.6, 7.0 | 3.4, 5.1 | 537, 1,539 |
| Quaking aspen | 3.9, 6.5 | 0.7, 1.4 | 125, 293 |
| Joshua tree | 3.2, 4.8 | 1.5, 2.4 | 281, 950 |
| Quiver tree | 2.6, 3.8 | 1.2, 2.0 | 317, 840 |
| Rhododendron | 1.3, 1.9 | 0.9, 1.4 | 1,364, 3,386 |
| Bougainvillea | 1.5, 2.3 | 1.3, 2.0 | 1,601, 4,995 |
| Lilac | 1.6, 2.5 | 1.2, 1.8 | 1,348, 4,265 |
| Gorse | 1.0, 1.5 | 0.7, 0.9 | 2,494, 6,687 |
| Hibiscus | 1.6, 2.4 | 1.2, 2.0 | 1,794, 6,577 |
| White stinkwood | 5.0, 8.2 | 2.4, 4.0 | 437, 1,727 |
| Chinese hackberry | 3.9, 6.0 | 2.6, 3.9 | 544, 1,898 |
| Common hook-thorn | 3.2, 4.8 | 2.1, 3.4 | 372, 1,106 |
| Karee | 3.1, 4.7 | 2.6, 4.0 | 678, 2,106 |
| Canary Island pine | 7.6, 16.2 | 1.5, 3.0 | 234, 1,757 |
| Wild olive | 3.0, 4.7 | 2.2, 3.2 | 482, 1,389 |
| Ankle thorn | 4.4, 7.0 | 2.2, 3.4 | 409, 1,474 |
| Red ironbark | 6.6, 12.2 | 2.6, 4.2 | 432, 1,758 |
| Pink flame tree | 8.2, 17.9 | 2.2, 4.3 | 329, 2,290 |
| River bushwillow | 3.5, 5.4 | 2.6, 3.9 | 647, 1,935 |
| River oak | 7.7, 16.5 | 3.5, 5.6 | 656, 4,166 |
| Sweet thorn | 3.3, 4.9 | 2.0, 3.1 | 444, 987 |
| Pin oak | 7.5, 15.6 | 3.0, 5.9 | 626, 4,163 |
| Fever tree | 3.6, 5.4 | 2.1, 3.1 | 383, 740 |
| Glossy privet | 3.0, 4.5 | 2.0, 3.1 | 438, 1,278 |
| Sweet viburnum | 1.6, 2.4 | 1.1, 1.7 | 5,031, 16,284 |
| Magenta lilly pilly | 3.5, 6.2 | 1.4, 2.2 | 4,602, 21,606 |
| Bay laurel | 3.1, 5.4 | 1.3, 2.4 | 2,870, 14,868 |
| Japanese barberry | 1.0, 1.5 | 0.8, 1.1 | 7,329, 20,379 |
| Num-num | 1.4, 2.1 | 1.0, 1.5 | 3,494, 10,616 |
| Cape plumbago | 1.5, 2.3 | 1.3, 1.9 | 5,853, 20,214 |

The habitats were checked against Wikipedia's articles, and the heights are from them (2026-12-29): the middle of the
usual range, or about three quarters of a height that one grows "up to". The quiver tree's is from SANBI's PlantZAfrica
and the saucer magnolia's from the Royal Horticultural Society and the Morton Arboretum. The barberry's height is the
Royal Horticultural Society's, and the num-num's and the plumbago's are from PlantZAfrica (2026-12-31):

| Species | Latin name | Height | From | Climate | Ground |
|---|---|---|---|---|---|
| Oak | *Quercus robur* | 20 m | Most of Europe and western Asia | Temperate | Deep heavy lowland soil, seldom thin chalk |
| Birch | *Betula pendula* | 20 m | Europe and temperate Asia, and high ground in Morocco | Cool, in full light | Dry sandy or acid soil, often the first tree on bare or burnt land |
| Fir | *Abies alba* | 45 m | Mountains of central and southern Europe | Cold and humid, with 1000 mm of rain or more | Mountain slopes, mainly at 500 to 1700 m |
| Willow | *Salix babylonica* | 17 m | Northern China, Korea, Mongolia, Japan and Siberia | Temperate, and dry where it is wild | Planted for thousands of years, most often beside water |
| Box | *Buxus sempervirens* | 5 m | Western and southern Europe, north-west Africa and south-west Asia | Temperate to Mediterranean, in shade or sun | Chalk and limestone slopes |
| Cherry | *Prunus serrulata* | 10 m | China, Korea and Japan | Temperate, in full sun | Moist soil that drains well |
| Plane | *Platanus × hispanica* | 30 m | A hybrid of cities, of an American plane and an oriental one | Temperate, in full sun | Any deep soil, even one packed hard under a street |
| Poplar | *Populus nigra* | 25 m | Europe, south-west and central Asia and north-west Africa | Temperate, in full light | Wet ground on the flood plains of rivers |
| Pine | *Pinus sylvestris* | 26 m | Europe and northern Asia, from Scotland to eastern Siberia | Cool to subarctic, in full light | Poor sandy soil, rock and peat bogs |
| Ginkgo | *Ginkgo biloba* | 27 m | China | Temperate, in full sun | Moist soil that drains well, often by streams |
| Baobab | *Adansonia digitata* | 15 m | Africa south of the Sahara, and southern Arabia | Hot and dry, with a rainy season | Savanna and scrub |
| Giant sequoia | *Sequoiadendron giganteum* | 67 m | Western slopes of the Sierra Nevada, California | Dry summers and snowy winters, at about 1400 to 2150 m | Deep moist soil that drains well, in groves |
| Japanese maple | *Acer palmatum* | 8 m | Japan, Korea, China and the far east of Russia | Temperate, in part shade under taller trees | Soil that drains well |
| Sugar maple | *Acer saccharum* | 30 m | Eastern Canada and the eastern United States | Cool, with a hard frost each winter | Hardwood forest, on any soil but sand, desert and swamp |
| Umbrella thorn | *Vachellia tortilis* | 16 m | Most of Africa, and the Middle East | 0 to 50 C, with 100 to 1000 mm of rain | Savanna and the Sahel, on sandy, stony or alkaline soil |
| Dragon's blood tree | *Dracaena cinnabari* | 7 m | The Socotra archipelago, Yemen | Arid, high on the islands | Dry mountains where few other trees can live |
| Jacaranda | *Jacaranda mimosifolia* | 15 m | Bolivia, southern Brazil, Paraguay, Uruguay and northern Argentina | Subtropical, in full sun | Dry woodland, savanna and Andean valleys, to 2600 m |
| Italian cypress | *Cupressus sempervirens* | 26 m | Eastern Mediterranean and Iran | Hot dry summers and mild rainy winters | Acid or alkaline soil, and it bears drought |
| Stone pine | *Pinus pinea* | 16 m | Spain and Portugal, and perhaps more of the Mediterranean | Hot dry summers and mild wet winters | Sandy soil, often near the coast |
| Norway spruce | *Picea abies* | 45 m | Northern, central and eastern Europe | Cool temperate to boreal | Moist acid soil, to high in the mountains |
| European beech | *Fagus sylvatica* | 30 m | Most of Europe, from Sweden to Sicily | Humid, and in the south only on mountains | Soil that drains well, chalk or lightly acid |
| Horse chestnut | *Aesculus hippocastanum* | 29 m | The Balkans | Temperate | Mixed forest on mountains, and parks and avenues everywhere else |
| Olive | *Olea europaea* | 10 m | The Mediterranean, and farmed there for thousands of years | Hot dry summers and mild wet winters | Poor stony soil, and limestone |
| Flame tree | *Delonix regia* | 10 m | Madagascar | Tropical, with a dry season | Dry forest that loses its leaves |
| Monkey puzzle | *Araucaria araucana* | 35 m | The southern Andes of Chile and Argentina, and the coast range of Chile | Cool and wet, with snow in winter | Volcanic soil that drains well, mostly at 1000 to 1700 m |
| River red gum | *Eucalyptus camaldulensis* | 20 m | Australia | Hot and often arid | River banks and flood plains, where there is water under the ground |
| Saucer magnolia | *Magnolia × soulangeana* | 7 m | A garden hybrid of two Chinese magnolias, first raised in France | Temperate, sheltered from late frost | Moist soil, even with some lime |
| Cedar of Lebanon | *Cedrus libani* | 30 m | Mountains of Lebanon, western Syria and southern Turkey | Dry summers and snowy winters | Rocky limestone slopes and ridges that drain well |
| Quaking aspen | *Populus tremuloides* | 16 m | North America, from Alaska to Mexico | Cool, and high up in the south | Soil that drains well, often in groves from one root |
| Joshua tree | *Yucca brevifolia* | 11 m | South-western United States and north-western Mexico | Desert | Mostly the Mojave Desert, at 400 to 1800 m |
| Quiver tree | *Aloidendron dichotomum* | 7 m | The Northern Cape of South Africa, and southern Namibia | Desert, with a little rain in winter | Rocky ground and coarse sand |
| Rhododendron | *Rhododendron ponticum* | 5 m | Spain, Portugal and the Caucasus | Mild and moist, in shade | Acid soil, in woods and on moors |
| Bougainvillea | *Bougainvillea glabra* | 3.2 m | Brazil | Tropical to subtropical, without frost, in full sun | Soil that drains well, and it bears drought |
| Lilac | *Syringa vulgaris* | 6.5 m | The southern Balkans | Temperate, in full sun | Rocky hills, on neutral or limy soil |
| Gorse | *Ulex europaeus* | 3.4 m | Western Europe | Mild and moist, in full sun | Heath and coast, on poor sandy acid soil |
| Hibiscus | *Hibiscus rosa-sinensis* | 3.7 m | Only gardens, a hybrid that Polynesians made in the Pacific | Tropical to subtropical, without frost | Moist soil that drains well |
| White stinkwood | *Celtis africana* | 12 m | Large parts of Africa south of the Sahara, and Yemen | Wet forest to dry open country, leafless in winter where there is frost | Forest, savanna and mountain gorges |
| Chinese hackberry | *Celtis sinensis* | 20 m | Eastern China, Korea, Japan and Taiwan | Warm temperate to subtropical | Slopes at 100 to 1500 m |
| Common hook-thorn | *Senegalia caffra* | 7.5 m | Southern Africa, from the Cape to Botswana, Zimbabwe and Mozambique | Bears frost, fire and drought once it is grown | Open woodland, grassland, rocky hillsides and by streams |
| Karee | *Searsia lancea* | 6 m | South Africa, on the Highveld and in the Bushveld | Bears frost and drought | Open country and woodland, but not the Lowveld |
| Canary Island pine | *Pinus canariensis* | 35 m | The Canary Islands | Subtropical, without hard frost, on much mist or little rain | Mountain slopes, where it sprouts again after a fire |
| Wild olive | *Olea europaea subsp. cuspidata* | 8.5 m | Africa south of the Sahara, western Asia, the Himalayas and southern China | Mostly dry | Dry woodland and forest |
| Ankle thorn | *Vachellia robusta* | 15 m | Eastern and southern Africa, from Ethiopia to South Africa | Warm and rather dry | Woodland, and dry forest near the coast |
| Red ironbark | *Eucalyptus sideroxylon* | 30 m | Eastern Australia, from Queensland to Victoria | Warm and rather dry | Woodland |
| Pink flame tree | *Brachychiton discolor* | 22 m | Eastern Australia | Warm | The drier rainforests |
| River bushwillow | *Combretum erythrophyllum* | 9.5 m | Southern Africa, from Namibia to Mozambique | Bears frost and drought | River banks, and where there is water under the ground |
| River oak | *Casuarina cunninghamiana* | 25 m | Australia and New Guinea | Warm | The banks of freshwater rivers and streams |
| Sweet thorn | *Vachellia karroo* | 9 m | Southern Africa, from Angola to Mozambique and the Cape | Largest with 800 to 900 mm of rain, but lives in the dry Karoo | Open woodland and wooded grassland, on deep soil |
| Pin oak | *Quercus palustris* | 20 m | Eastern and central United States | Temperate | Wet acid soil on low ground, never limy or sandy |
| Fever tree | *Vachellia xanthophloea* | 20 m | Eastern and southern Africa, from Kenya to South Africa | Warm | Lake shores, swamps and river banks, where there is water under the ground |
| Glossy privet | *Ligustrum lucidum* | 10 m | The southern half of China | Warm temperate | Gardens and hedges, from which it has gone wild in many countries |
| Sweet viburnum | *Viburnum odoratissimum* | 9 m | China, Japan, the Himalayas and south-east Asia | Warm, without frost | Planted in gardens nearly everywhere it is seen |
| Magenta lilly pilly | *Syzygium paniculatum* | 15 m | New South Wales | Warm and moist | Rainforest |
| Bay laurel | *Laurus nobilis* | 12.5 m | The Mediterranean | Mild, near the sea | What is left of the old laurel forests, and gardens |
| Japanese barberry | *Berberis thunbergii* f. *atropurpurea* | 1.4 m | Japan | Temperate, and it bears hard frost | Hillsides and open woods, on nearly any soil, and hedges |
| Num-num | *Carissa macrocarpa* | 3 m | The coast from the Eastern Cape to Mozambique | Subtropical, and it bears wind with salt in it | Dunes, and coastal bush and forest |
| Cape plumbago | *Plumbago auriculata* | 3 m | South Africa, from the southern Cape to KwaZulu-Natal | Subtropical, with light frost at the most | Thickets and scrub |

The cherry, the jacaranda, the magnolia, the horse chestnut, the two flame trees, the sweet thorn, the privet and most
of the bushes are in blossom, with [flowers](leaves.md#flowers) on two fifths of their young shoots. So the flowers are
in clusters, and the leaves show between them. A cherry or a magnolia may flower before its leaves are out, but these
have them. The ginkgo, the aspen and the two maples are in their autumn colours. The barberry is the purple one that's
planted, red all summer. Any tree may be in blossom. A willow's leaf is a whole hanging twig: a long stalk with
[leaflets](leaves.md#a-leafs-outline) along it. Its branches go up, and only the twigs hang.

A bark is one of three kinds ([`ESolidBark`]): plates with furrows between, as an oak's; smooth with marks across it, as
a birch's and a cherry's; or in flakes, as a plane's. A plate slopes down to its furrows over a quarter of its shorter
side. Until 2026-12-28 it was a quarter of how far across it was, so a birch's flat plates were all slope and it came
out grey.

`SiberCity/Tools/TreeBuilder` draws the species with a path tracer, for a look at one with all its leaves.

### Places

[`PlantPlaces.h`] has places and the trees found there today, wild or planted. They're one inside another: southern
Africa, South Africa, Gauteng, Johannesburg. A tree's habitat says where it's from, and a place says what's there: a
jacaranda is from South America, and is the commonest tree in Johannesburg's streets.

A place's trees are counted ones, apart for its streets, its parks, its gardens and its nature reserves
([`EPlantGround`]). Johannesburg's are from a sample of 1,186 trees in J. Freimond's *Quantifying and Mapping Urban
Ecosystem Services in Johannesburg, South Africa* (MSc, University of the Witwatersrand, 2024,
<https://hdl.handle.net/10539/42130>), appendix F, for the 139 kinds named to a species. A wider place has the trees of
the places in it, so Gauteng's are only Johannesburg's until another of its cities is added.

- [`CanChoosePlace`] is whether a place can be where something is: a province or a city, with a count in it. A region
  and a country are too wide to have trees of their own.
- [`GetPlaceTrees`] gives the species of the library that are on a kind of ground there, and how many were counted.
- [`PickPlaceTree`] picks one of them, as often as it was counted.

The 18 species were chosen by how many were counted. The library has these shares of all the trees that were:

| | Streets | Parks | Gardens | Reserves |
|---|---|---|---|---|
| With 36 species | 45% | 7% | 4% | 3% |
| With the 18 | 69% | 47% | 35% | 52% |

### What it measured

Release x64, the default tree without its leaves (2026-12-24). Its leaves take 0.1 to 0.2 s more, 0.4 s at 30 years:

| Age | Points | Faces | Seconds | Coarse faces | Coarse seconds |
|---|---|---|---|---|---|
| 10 | 544 | 17,564 | 0.53 | 4,454 | 0.004 |
| 15 | 1,744 | 26,114 | 0.49 | 13,864 | 0.016 |
| 20 | 4,559 | 51,808 | 0.45 | 35,970 | 0.042 |
| 25 | 9,619 | 100,296 | 0.43 | 75,530 | 0.11 |
| 30 | 18,988 | 193,814 | 0.57 | 149,780 | 0.24 |

Nearly all of a whole tree's time is meshing the solid, which is 0.3 to 0.5 s whatever the age, because its cells are
sized by its thinnest stem. Thinner stems in the solid cost much more. With those a quarter of the trunk's thickness a
20 year old has 21 limbs in it; with an eighth it has 69, and takes 4 s.

## Not done

- A stem pointing straight down has a jump in its bark, as there's no one way to turn it upright.
- Where a tube leaves the solid the bark changes from the solid's texture to the strips', which don't line up.
- A tube passes into what it grows from with no blend, which shows on one just too thin for the solid.
- Two stems that grow through each other are blended if both are thick, as if one grew from the other.

- A bush has one short stem from the ground, and not several.
- Nothing hangs from a branch to the ground and roots there, so there's no banyan or mangrove.
- A species' settings give its shape and not its size: a baobab of 18 years is as high as a magnolia.
- A place has no bushes, grasses or flowers, as the survey counted only trees.
- The common hook-thorn was compared with one photograph of a whole tree, as no more were found.

Its tests are `TestProceduralLib/TestShapeStems.cpp`, `TestProceduralLib/TestMeshTree.cpp` and
`TestProceduralLib/TestTreeSpecies.cpp`, and the places' are `TestProceduralLib/TestPlantPlaces.cpp`; the times are
printed when `TREE_REPORT` is set, and `TREE_FILE` names a file the trees' triangles are written to.
