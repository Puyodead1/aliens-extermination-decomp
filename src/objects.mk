# Object files in link order. Names map to src/<name>.c.
# The original link order is being reconstructed from the image layout
# (see docs/layout.md); stubs.c is temporary and goes away as code is matched.
OBJECTS := \
	ai \
	apc \
	bursty \
	ctower \
	dburster \
	dragon \
	egg \
	gunbase \
	guntri \
	hose \
	huggy \
	jarhead \
	playerctl \
	rover \
	slug \
	synth \
	synthload \
	utility_light \
	victim \
	warrior \
	game \
	collide \
	chunk \
	debug \
	text \
	effects \
	blood \
	trail \
	blast \
	firering \
	flame \
	piece \
	shard \
	muzzle \
	pfx \
	spray \
	hitfx \
	tv \
	gameobj \
	gun \
	hier \
	hiscore \
	special \
	light \
	mdlload \
	loader \
	main \
	math3d \
	model \
	prop \
	audio \
	dongle \
	gs \
	hid \
	win32 \
	ballistic \
	player \
	pickup \
	pug \
	queen \
	rocket \
	scene \
	script \
	select \
	skin \
	draw \
	skins \
	spawn \
	sprite \
	tex \
	hud \
	bossbar \
	settings \
	menu \
	camera \
	shader \
	zg \
	avi \
	zio \
	pool \
	zsys \
	stubs

# Objects compiled without /Gr (cdecl by default).
NOGR_OBJECTS := dongle

# Stand-ins for prebuilt libraries that cannot be obtained (src/lib/<name>.c),
# each built into build/<name>.lib.
STUBLIBS := dongle
