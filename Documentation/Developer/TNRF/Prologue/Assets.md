# Last Bus Home asset sources

## The Draw

The Pocket handset and bubble art, AfterHours skyline, desktop icons and arcade sprites are original project artwork. The UI uses the bundled Alegreya Sans fonts. Room Weather, Six Numbers, Blue Envelope and Soft Floor are original synthesised audio. The tap reuses Shelf Click. The desktop and messages are local fiction. The courier, building and remainder of the flat use existing project models. The curved monitor uses Foregate Opening Workspace and Foregate Viewport.

The Draw.glb contains the Blender bedroom built from the two supplied room views and floor plan, the temporary articulated Marcel, and retained sections from Worcester Locations with the old door and wardrobe removed. The title uses fixed outlines converted to meshes from locally installed Arial Bold and Impact. No font files or reference photos are bundled with the model. The printer and monitor are static props during exploration. The phone and computer keep their existing interactive modes. Desk power.glb is derived from The Draw.glb by Tools/make_desk_power.py. It contains dark shells over the lit parts of the tower and an amber copy of the monitor LED. It has no other source.

## Blender location pass

The static Blender bake adds window reveals, joinery, pleated fabric, furniture, street furniture and waterside details. It preserves separate normals and UVs at seams and bakes short-range visibility into vertex colours. The original curtain prop remains in the old room atlas with its renderer disabled. The replacement uses folded cloth geometry. The interior model interprets the creator-supplied drawing. No plan, aerial or street imagery is packaged with the game. See [location evidence and credits](Worcester.md).

The relief maps use normal, roughness, occlusion and diffuse inputs from Poly Haven under [CC0](https://polyhaven.com/license). The sources include [red brick 03](https://polyhaven.com/a/red_brick_03), [concrete pavement](https://polyhaven.com/a/concrete_pavement), [rusty metal 02](https://polyhaven.com/a/rusty_metal_02), [metal plate](https://polyhaven.com/a/metal_plate), [denim fabric](https://polyhaven.com/a/denim_fabric), [grey plaster](https://polyhaven.com/a/grey_plaster), [grey roof tiles](https://polyhaven.com/a/grey_roof_tiles), [brown planks 03](https://polyhaven.com/a/brown_planks_03), [granite tile](https://polyhaven.com/a/granite_tile), [brushed concrete](https://polyhaven.com/a/brushed_concrete), [asphalt 02](https://polyhaven.com/a/asphalt_02). Only the Blender previews use [Qwantani Dusk 1 Pure Sky](https://polyhaven.com/a/qwantani_dusk_1_puresky).

The playable opening starting in `Scenes/Heaven.rmscene` and the Cathedral and Viaduct previews share these sources. The tables also cover retained assets from earlier cuts. The original sign art, raised cast lettering, monitor graphics, painted lighting, procedural sky and water patterns remain layered with the source textures. Only the white cover uses an interface panel.

[Divine Audit.wav](../../../../Projects/TNRF/Assets/Audio/Divine%20Audit.wav) is the original score, retimed to 215 seconds in stereo 24 kHz, 16-bit PCM. It keeps the quotation and drum rattle from `Divine Lottery.wav`. The arrangement uses synthesised harp, choir, bells, brass and plucked strings. Three musical voices distinguish the manager, clerk and courier. Listen for the drawing of the six balls, the pause over the book, the door bursting open, the falling portrait and the launch. The piano and rain from `Last Bus Home.wav` enter at 110 seconds. From 116 seconds the mix follows the original 99-second Worcester cut. The six `Divine Audit - <scene>.wav` cues use source intervals 116–126, 126–151, 151–164, 164–177, 177–190 and 190–215 seconds with 4 ms ramps at the edges. Keep `Divine Lottery.wav` and `Special Delivery.wav` for earlier versions.

The Heaven set uses original geometry built in Blender. The palace has twin belfries and a central stair. Inside, a blue vault spans the admissions desks. The lottery machine has a gilt turntable and six velvet cups. The pearl-set gates swing away from the hall on separate hinges. A separate corridor leads to the director’s office. Keep the office door animation independent of the pearly gates.

The earlier `Celestial Office.glb` supplied the couriers, translucent wings, drum, numbered balls, ticket, hinged book and cast lettering. The earlier quotation and HEAVEN lettering used Georgia baked into geometry. The current floating dialogue uses Georgia Bold for the manager, Alegreya Sans Bold for the clerk and Trebuchet MS Bold for the cyan courier. These lines ship as meshes. No Georgia or Trebuchet MS font files are included. The project bundles Alegreya Sans Bold under the [SIL Open Font License](../../../../Projects/TNRF/Assets/Fonts/OFL.txt). The five older transition props are retained inactive.

Worcester Transitions.glb contains just the 17 meshes retained from Last Bus Home.glb. The source and its original IDs remain available for authoring. The active shot references the smaller model to avoid importing 106 unused meshes. The retained meshes are the rain layers, monitor surfaces, desk, headphones and five transition props.

## Vehicles

The [Mint model catalogue](https://github.com/mintdotgg/free-3d-models) publishes these models under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The local GLBs hold the adapted meshes. Each uses the source base colour atlas, resampled to 1536 pixels square. The conversion retains the source normals and UVs with scale correction. The cars are about 4.0 to 4.7 metres long, the van 6.15 metres and the three rail vehicles 16.38 metres each. The train adds lit windows, seated silhouettes, couplings and roof equipment. It is fictional.

| Source | Local material |
| --- | --- |
| [Blue Hatchback Car](https://mint.gg/free-3d-models/blue-hatchback-car) | Traffic blue-hatchback-car |
| [Diesel Passenger Railcar](https://mint.gg/free-3d-models/diesel-passenger-railcar) | Traffic diesel-passenger-railcar |
| [Gray Station Wagon](https://mint.gg/free-3d-models/gray-station-wagon) | Traffic gray-station-wagon |
| [Modern Passenger Train Coach](https://mint.gg/free-3d-models/modern-passenger-train-coach) | Traffic modern-passenger-train-coach |
| [Red Hot Hatchback](https://mint.gg/free-3d-models/red-hot-hatchback) | Traffic red-hot-hatchback |
| [Silver Sedan Car](https://mint.gg/free-3d-models/silver-sedan-car) | Traffic silver-sedan-car |
| [White Delivery Van](https://mint.gg/free-3d-models/white-delivery-van) | Traffic white-delivery-van |
| [Car Wheel and Tire](https://mint.gg/free-3d-models/car-wheel-and-tire) | Traffic car-wheel-and-tire |

The moving saloon has four wheel pivots in Worcester Traffic.glb. The parked cars use fixed meshes. The earlier chase and its second moving car are archived.

## Scenery and finishes

[Poly Haven](https://polyhaven.com/license) releases these textures under CC0. Station Brick and Station Tar use the 2K diffuse images. The others use 1K diffuse images with greyscale, levels, tint or detail blended into original artwork. Light and display materials use a lighter treatment to preserve legibility. The traffic atlases above are independent of this table.

| Source | Local materials |
| --- | --- |
| [asphalt 02](https://polyhaven.com/a/asphalt_02) | Foregate Asphalt2, Foregate Asphalt3, Foregate Asphalt4, Station Tar |
| [brown planks 03](https://polyhaven.com/a/brown_planks_03) | Foregate Timber, Foregate Varnish |
| [brushed concrete](https://polyhaven.com/a/brushed_concrete) | Severn Quay, Severn Stone |
| [concrete pavement](https://polyhaven.com/a/concrete_pavement) | Foregate Cobble, Foregate Paving |
| [denim fabric](https://polyhaven.com/a/denim_fabric) | Foregate Linen, Foregate Road Twill, Foregate Velvet |
| [forest leaves 02](https://polyhaven.com/a/forest_leaves_02) | Foregate Leaf, Severn Moss |
| [granite tile](https://polyhaven.com/a/granite_tile) | Severn Ashlar, Severn Tide |
| [grey plaster](https://polyhaven.com/a/grey_plaster) | Foregate Courier, Foregate Court, Foregate Depot, Foregate Flat, Foregate Messages, Foregate Night, Foregate Opening Lobby 0, Foregate Opening Workspace, Foregate Paint, Foregate Pane, Foregate Road Brushed, Foregate Viewport, Severn Squall, Station Board, Station Coffee, Station Keep, Station Lit, Station Moon, Station Notice, Station Poster, Station Rift, Station Shop, Station Shut, Station Stop, Station Studio, Station Times, Station Tix |
| [grey roof tiles](https://polyhaven.com/a/grey_roof_tiles) | Foregate Slate, Severn Slate |
| [metal plate](https://polyhaven.com/a/metal_plate) | Foregate Brass, Foregate Lead, Foregate Neon, Severn Neon, Station Enamel, Station Neon |
| [red brick 03](https://polyhaven.com/a/red_brick_03) | Foregate Brick, Station Brick |
| [rusty metal 02](https://polyhaven.com/a/rusty_metal_02) | Foregate Iron |

## Worcester Locations

[Location research and elevation credits](Worcester.md) cover the models for the cathedral, Foregate, New Street, Blackpole Retail Park, Diglis and John Gregory Court. Worcester Locations.glb holds the new architecture and scenery. Worcester Night Service.glb belongs to the earlier cut. The [Mint catalogue](https://github.com/mintdotgg/free-3d-models) includes AI-generated models. The following CC0 props supplement the original buildings.

| Source | Material |
| --- | --- |
| [Beach Cruiser Bicycle](https://mint.gg/free-3d-models/beach-cruiser-bicycle) | County beach-cruiser-bicycle |
| [Cafe Bistro Table](https://mint.gg/free-3d-models/cafe-bistro-table) | County cafe-bistro-table |
| [Hanging Basket Plant](https://mint.gg/free-3d-models/hanging-basket-plant) | County hanging-basket-plant |
| [Narrowboat Canal Boat](https://mint.gg/free-3d-models/narrowboat-canal-boat) | County narrowboat-canal-boat |
| [Oak Tree](https://mint.gg/free-3d-models/oak-tree) | County oak-tree |
| [Potted Maidenhair Fern](https://mint.gg/free-3d-models/potted-maidenhair-fern) | County potted-maidenhair-fern |
| [Potted Pink Hydrangea](https://mint.gg/free-3d-models/potted-pink-hydrangea) | County potted-pink-hydrangea |
| [Potted Red Geranium](https://mint.gg/free-3d-models/potted-red-geranium) | County potted-red-geranium |
| [Potted Rose Bush](https://mint.gg/free-3d-models/potted-rose-bush) | County potted-rose-bush |
| [Round Green Bush](https://mint.gg/free-3d-models/round-green-bush) | County round-green-bush |
| [Stackable Cafe Chair](https://mint.gg/free-3d-models/stackable-cafe-chair) | County stackable-cafe-chair |
| [Topiary Ball Tree in Planter](https://mint.gg/free-3d-models/topiary-ball-tree-planter) | County topiary-ball-tree-planter |

## Bedroom

Inside Mere Court.glb is the historical asset name for the room in the John Gregory Court shot. The 4096-square atlas packs the following sources, with padding around each entry. The game supplies the monitor content and the temporary white figure separately.

| Atlas slot | Source |
| --- | --- |
| 0 | [Gaming Chair](https://mint.gg/free-3d-models/gaming-chair) |
| 1 | [Desktop 3D Printer](https://mint.gg/free-3d-models/desktop-3d-printer) |
| 2 | [Chest of Drawers](https://mint.gg/free-3d-models/chest-of-drawers) |
| 3 | [Desktop Computer Monitor](https://mint.gg/free-3d-models/desktop-computer-monitor) |
| 4 | [Gaming Desk](https://mint.gg/free-3d-models/gaming-desk) |
| 5 | [Mechanical Keyboard](https://mint.gg/free-3d-models/mechanical-keyboard) |
| 6 | [RGB Gaming Mouse](https://mint.gg/free-3d-models/rgb-gaming-mouse) |
| 7 | [Gaming PC Tower](https://mint.gg/free-3d-models/gaming-pc-tower) |
| 8 | [Desktop Computer Speakers](https://mint.gg/free-3d-models/desktop-computer-speakers) |
| 9 | [Vintage Wooden Radio](https://mint.gg/free-3d-models/vintage-wooden-radio) |
| 10 | [Desk Lamp](https://mint.gg/free-3d-models/desk-lamp) |
| 11 | [Stack of Books](https://mint.gg/free-3d-models/stack-of-books) |
| 12 | [Window Curtains](https://mint.gg/free-3d-models/window-curtains) |
| 13 | [Modern Floor Lamp](https://mint.gg/free-3d-models/modern-floor-lamp) |
| 14 | [Potted Monstera Plant](https://mint.gg/free-3d-models/potted-monstera-plant) |
| 15 | [Spider Plant in Pot](https://mint.gg/free-3d-models/spider-plant-in-pot) |
| 16 | [Framed Painting](https://mint.gg/free-3d-models/framed-painting) |
| 17 | [Light Switch](https://mint.gg/free-3d-models/light-switch) |
| 18 | [Paper Takeaway Coffee Cup](https://mint.gg/free-3d-models/paper-takeaway-coffee-cup) |
| 19 | [Composition Notebook](https://mint.gg/free-3d-models/composition-notebook) |

## Walkers

[Tevy Casual Walker](https://tevy.dev/models/casual-walker) supplies the CC0 model and clips. Worcester Walkers.glb holds poses sampled offline from LOD2. Walk uses 30 poses, idle 20 and look around 40. Six clothing variants reuse the geometry. The scene stores these meshes under the inactive Shared poses parent for GUID-based lookup. Only the visible actors submit draws.

### Local PC artwork

Desktop/art contains original project resources. The numbered icons and folder are new desktop artwork. The chip, cone, gull and sky come from the project's AfterHours textures. The mist uses Foregate Night. Wall, town and studio use the prologue concept images B-Severn, Severn and B-Flat. Rain, station, castle, gate and sun are project captures Severn-After-Rain, Foregate-Street, Menu495, Nightfall and TNRF-Castle-Road respectively. The mock editor swaps stills and animates its orb. The desktop uses the bundled Lato fonts.
