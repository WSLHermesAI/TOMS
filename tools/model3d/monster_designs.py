"""monster_designs.py -- what each common monster looks like in 3D (docs/engine/31_LOW_POLY_MONSTERS.md §5). Plain data, read by paint_bosses.py.

DESIGNS: the monsters whose only 2D art is a 32-pixel sprite. Capling's painting gives the style; these words say who stands there
instead, with the sprite's shape and colours. CONCEPTS: those with a painting of their own: its file, and what has to change.
With so few triangles only big simple shapes come out well: no thin tails, chains, whiskers, loose cloth or separate hairs.
Everybody stands on two legs with two free arms, because they all play the bosses' animations.
"""

STYLE = ('A character sheet front view for 3D modelling, in exactly the same cute glossy cartoon painting style as the picture. Replace the mushroom by a completely different '
         'cute fantasy monster, with no mushroom cap: ')
SHAPE = (' It has a big head, big round shiny eyes and a small simple body made only of big, smooth, thick shapes. It stands upright on two short thick legs with a clear white gap between them. '
         'Both short thick arms are straight, held out sideways and slightly down, far from the body, with wide white gaps between each arm and the body; both hands are empty. '
         'Nothing thin, nothing floating. Symmetrical, facing the viewer. No shadow, no ground. Clean even light, full body in frame, plain white background.')

DESIGNS = {
    # the tower
    'slime': 'a round bright green jelly slime with a friendly smile, two stubby jelly arms and two stubby jelly feet, solid and not see-through.',
    'bat': 'a chubby dark purple bat with big pointed ears, two tiny white fangs, two short thick arms, and two big thick dark purple bat wings on its back, higher than the arms.',
    'skeleton': 'a small skeleton soldier with a big round white skull, black eye holes with a small white light in each, a thick white rib body and thick bone arms and legs, a small brown leather belt.',
    'wraith': 'a grey-violet ghost like a thick hooded cloak with a round dark face, two round white eyes, two thick sleeves for arms, and two short feet under a short scalloped hem.',
    'demon': 'a small dark red imp with two short cream horns, yellow eyes, a wide grin with two fangs, a dark red belly and black hands and feet.',
    # the forest
    'mossling': 'a little forest spirit with a big thick dome of olive green moss as its hair, a brown wooden face and body, and a small green leaf belt.',
    'sprout_imp': 'a green imp with a pointed red hat with one green leaf on its tip, big pointed ears, a cheeky grin, a red vest and brown shoes.',
    'thorn_boar': 'a pink-red boar with a big flat snout, two short white tusks, and a thick green bush of leaves with a few big thorns over its head and back.',
    'forest_wolf': 'a grey wolf with a light grey muzzle and belly, two pointed ears, yellow eyes and a thick fur collar.',
    'horn_beetle': 'a beetle with a shiny emerald green shell on its back, one big thick curved horn on its head, a cream belly, and dark red-brown arms and legs.',
    'toadstool': 'a grumpy toadstool person with a big dark red mushroom hat with cream spots, a cream face with frowning brows, and a cream body.',
    'vine_snake': 'a green snake with a wide cobra hood, a pale green striped belly, yellow eyes, and two leaves on its head; its body is one thick upright column with two stubby arms and two stubby feet.',
    'bear_cub': 'a brown bear cub with round ears, a cream muzzle, a cream belly and dark brown paws.',
    'pixie': 'a trickster pixie with silver-blue skin, a smooth cap of lavender hair, long pointed ears, a short lavender dress, and four small thick butterfly wings on its back.',
    'bandit': 'a forest bandit with an olive green hood, a brown cloth mask over the mouth, sharp eyes, a green tunic, a wide brown belt with a big buckle, and brown boots.',
    # the caves
    'red_bat': 'a chubby bright red bat with big pointed ears, a pale face, yellow eyes, two tiny fangs, two short thick arms, and two big thick red bat wings on its back, higher than the arms.',
    'rock_crab': 'a crab with a round grey boulder as its shell and body, two short thick red-grey arms that join two big round crab claws to the body, short thick red-grey legs, a small smile, and big eyes on the front of the boulder.',
    'mole_miner': 'a brown-violet mole with a pink nose, a yellow miner helmet with a round lamp, small round glasses, a dark red vest and big pink digging hands.',
    'crystal_spider': 'a round dark blue spider with big pale blue crystals growing on its back, four eyes, only two thick arms and two thick legs, and a white crystal pattern on its belly.',
    'cave_troll': 'a brown troll with a big nose, big ears, a heavy brow, a tuft of grey hair, a round belly, big hands, and a brown leather cloth round its hips.',
    'gem_slime': 'a round teal-green jelly slime with several big cut emerald gems on its head and shoulders, a sulky mouth, stubby jelly arms and feet, solid and not see-through.',
    'kobold': 'a small kobold scout with a red-brown lizard dog face, two short horns, a grey metal cap, a dark red scarf and a brown leather tunic.',
    'stone_lizard': 'a grey-green stone lizard with big scales like flat stones, a cream belly, a row of blunt stone spikes on its head, and a short thick tail.',
    'glow_worm': 'a plump brown worm person with a big glowing yellow round lamp belly, a yellow head with two short thick feelers, and blue-striped sides.',
    'ore_golem': 'a golem of round purple-grey rocks with big pink ore crystals on its shoulders, glowing pink eyes, and big square stone fists.',
    # the graveyard
    'zombie': 'a small zombie with green skin, messy short dark hair, sleepy eyes of two sizes, a torn dark green shirt, brown trousers and bare green feet.',
    'ghost_maiden': 'a ghost girl with pale white skin, a smooth helmet of short dark violet hair that ends at the chin, a thick white flower band on the hair, a simple white dress that ends at the knees, bare neck and shoulders with nothing behind them, and pale feet.',
    'bone_archer': 'a skeleton archer with a big white skull under a dark blue hood, thick bone arms and legs, a dark red vest, and a brown belt.',
    'mummy': 'a little mummy wrapped in wide cream bandages from head to foot, its only two eyes are round and golden yellow in one dark gap between the bandages, and a golden collar with a blue stone.',
    'vampire_bat': 'a big dark grey-violet bat with red eyes, big fangs, a red high collar like a vampire cape, two short thick arms, and two big thick grey bat wings on its back, higher than the arms.',
    'ghoul': 'a ghoul with grey-violet skin, a round bald head, glowing yellow eyes, pointed ears, a wide mouth with blunt teeth, and a torn dark red cloth round its hips.',
    'lich': 'a young lich apprentice with a white skull face with violet lights in the eyes, a big violet hood with a golden edge, and a violet robe that ends at the knees and shows two bony legs with boots.',
    'skull_knight': 'a knight in thick dull grey armour with a skull face in an open helmet, round shoulder plates, dark red cloth at the hips, and big steel gloves and boots.',
    'banshee': 'a banshee with pale blue skin, smooth ice blue hair in one thick shape down to the shoulders, a wide open singing mouth, dark blue eyes, and a short blue dress.',
    'grave_rat': 'a grey-pink rat with very big round ears, a pink nose, two big front teeth, red eyes, a ragged dark violet scarf and pink feet.',
    # the fire
    'salamander': 'a bright red-orange salamander with a yellow belly, big yellow eyes, a crest of three thick flame shapes on its head, and a short thick tail.',
    'magma_slime': 'a round slime of black rock crust with wide glowing orange cracks, a glowing orange face, stubby arms and feet, solid.',
    'fire_imp': 'a scarlet imp with a big round head, two short black horns, a tuft of solid orange flame hair, a white fang, a black vest, and black hands and feet.',
    'ember_wolf': 'a charcoal grey wolf with an orange belly and muzzle, glowing orange eyes, orange inner ears and a thick orange flame-shaped mane, solid.',
    'flame_spirit': 'a spirit whose head and body are one thick solid red and orange flame shape with a yellow-white face, with stubby flame arms and two stubby feet.',
    'lava_golem': 'a golem of dark brown rock with wide glowing red-orange lava lines and glowing yellow eyes; its thick rock arms are joined to its round shoulders without any gap and end in big square stone fists.',
    'fire_drake': 'a baby dragon with dark red scales, a cream belly, two short horns, orange eyes, and two short thick orange bat wings on its back.',
    'ash_wraith': 'an ash grey ghost like a thick hooded cloak with a dark round face, glowing orange ember eyes, two thick sleeves for arms, and two short feet under a short hem with an orange edge.',
    'phoenix_chick': 'a phoenix chick, a round red-orange baby bird with a golden belly, a yellow beak, a crest of three thick golden feathers, two thick short wings for arms, and thick orange legs.',
    'cinder_beetle': 'a beetle with a black shell on its back with glowing red edges, two short thick horns, a grey belly, red eyes and dark red arms and legs.',
    # the ice
    'ice_golem': 'a golem of big smooth light blue ice blocks with white snow on its shoulders and head, glowing blue eyes and big square ice fists, solid and not see-through.',
    'frost_wolf': 'a white and ice blue wolf with a dark blue-grey back, pointed ears, pale blue eyes and a thick white fur collar.',
    'yeti': 'a white shaggy yeti with a blue face, a big smile with two small tusks, short blue horns, a round body, and big blue hands and feet.',
    'ice_slime': 'a round ice blue jelly slime with a white snow cap on its head, a chilly smile, stubby jelly arms and feet, solid and not see-through.',
    'frost_fairy': 'a frost fairy with pale blue skin, smooth short white hair, a small crown of thick ice crystals, a short ice blue dress, and two thick rounded ice blue wings on its back.',
    'penguin_knight': 'a penguin knight with black and white feathers, an orange beak, a steel helmet, a steel breastplate with a red cross, two thick flippers for arms, and orange feet.',
    'ice_wraith': 'an ice blue ghost like a thick hooded cloak with a dark blue round face, glowing white eyes, two thick sleeves for arms with icicle edges, and two short feet under a short hem.',
    'mammoth': 'a baby mammoth with thick red-brown fur, a short thick trunk hanging down in front of its chest, two short white tusks, big round ears and big round feet.',
    'crystal_serpent': 'a sky blue serpent with a white belly, big blue crystals in a row on its head, blue eyes; its body is one thick upright column with two stubby arms and two stubby feet.',
    'blizzard_owl': 'a round white owl with light grey spots, big blue eyes, two thick feather tufts on its head, an ice blue scarf, two thick wings for arms and grey feet.',
    # the dark castle
    'dark_knight': 'a knight in thick black armour with dark violet edges, a closed helmet with two glowing red eyes, round shoulder plates, and big black gloves and boots.',
    'gargoyle': 'a grey-brown stone gargoyle with two short horns, pointed ears, yellow eyes, a grumpy mouth with two fangs, and two short thick stone bat wings on its back.',
    'demon_guard': 'a demon guard in bright red thick armour with a red helmet with two black horns, dark skin, yellow eyes, black gloves and black boots.',
    'shadow_assassin': 'a shadow assassin in dark violet cloth with a hood and a mask that shows only two bright violet eyes, a wide black belt, and soft black boots.',
    'chimera': 'a chimera with the face and thick golden brown mane of a lion, two curved goat horns, a dark green scaly belly, and lion paws.',
    'minotaur': 'a minotaur with a brown bull head, two big thick cream horns, a golden nose ring, a strong bare brown chest, and dark red trousers with a golden belt.',
    'dark_mage': 'a dark mage with a big black-violet hood, a shadowed face with two glowing red eyes, and a dark violet robe with red edges that ends at the knees and shows two legs with boots; both round grey hands are seen.',
    'hellhound': 'a black hound with dark violet fur, glowing red eyes, two short red horns, a red collar with big blunt studs, a red belly mark and red paws.',
    'armored_ogre': 'a big green-grey ogre with two lower tusks, a small steel cap, a round belly under a thick dark red and steel breastplate, and big hands.',
    'demon_general': 'a demon general with red-brown skin, two very big cream horns, a black beard in one thick shape, golden and dark red armour, and a short black cape behind its back.',
}

CONCEPTS = {   # its painting, and what has to change besides the pose
    'sproutle': ('moss_1', 'The round green sprout with two leaves on its head. It has two short thick green arms and two short thick green legs.'),
    'mossbun': ('moss_2', 'The green rabbit; its two ears are short and thick. Without whiskers.'),
    'buzzlet': ('honey_2', 'The bee; its two feelers are short and thick, its two wings are small and thick on its back, solid light yellow. Two short thick dark arms and two short thick dark legs.'),
    'tartling': ('sweet_2', 'The strawberry tart; two short thick red arms held out, two short thick legs.'),
    'bubbloon': ('tide_2', 'The jellyfish, solid and not see-through: a round teal head on a small round teal body with only two thick arms and two thick legs, without the other tentacles.'),
    'geodillo': ('stone_2', 'The purple armadillo stands up like a person, facing the viewer, with its shell of pink crystals on its back.'),
    'stormlet': ('storm_2', 'The sheep stands up on its two hind legs like a person, its front legs are its arms, thick.'),
    'tomebat': ('book_2', 'The bat without the book: its two short thick white arms are held out, and two small thick red bat wings are on its back, higher than the arms.'),
    'murkitten': ('night_2', 'The dark blue kitten stands up on its two short thick hind legs like a person, its front paws are its hands. The pink star on its head is thick. Without the tail.'),
}

# the monsters that wear another one's model
SAME = {'loot_runner': 'sprout_imp', 'treasure_imp': 'sprout_imp'}
