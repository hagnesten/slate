#include "templates/library/library.h"
#include "base/strings/strings.h"

const templates::design templates::designs [ ] = {
	{ "lower_third", "Lower third", "Titles", "A name bar that slides open in the lower left, with a title and a smaller line under it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Bar shape=rectangle width=640 height=104 color={color}\n"
		"property_set property=position value=440,900\n"
		"key_add property=scale time=0 value=0,100\n"
		"key_add property=scale time=0.5 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Title size=44 bold=true color=#14181d\n"
		"property_set property=position value=440,894\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=0.7 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=26 color=#14181d\n"
		"property_set property=position value=440,934\n"
		"key_add property=opacity time=0.45 value=0\n"
		"key_add property=opacity time=0.85 value=100" },
	{ "big_title", "Big title", "Titles", "A large centered title over a soft background, with a line that grows under it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_vignette\n"
		"layer_add_text text=\"{title}\" name=Title size=150 bold=true color=#ffffff\n"
		"property_set property=position value=960,500\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.8 value=100\n"
		"key_add property=tracking time=0 value=60\n"
		"key_add property=tracking time=1.5 value=0 ease=ease\n"
		"layer_add_shape name=Rule shape=rectangle width=520 height=8 color={color}\n"
		"property_set property=position value=960,610\n"
		"key_add property=scale time=0.4 value=0,100\n"
		"key_add property=scale time=1.2 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=40 color=#a3aab2\n"
		"property_set property=position value=960,680\n"
		"key_add property=opacity time=0.9 value=0\n"
		"key_add property=opacity time=1.5 value=100" },
	{ "quote_card", "Quote card", "Titles", "A quotation with an accent bar on the left and the speaker's name below.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Accent shape=rectangle width=12 height=300 color={color}\n"
		"property_set property=position value=360,520\n"
		"key_add property=scale time=0 value=100,0\n"
		"key_add property=scale time=0.6 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Quote size=64 color=#ffffff align=left\n"
		"property_set property=position value=420,500\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=1 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Speaker size=34 color={color} align=left\n"
		"property_set property=position value=420,640\n"
		"key_add property=opacity time=0.8 value=0\n"
		"key_add property=opacity time=1.4 value=100" },
	{ "glitch_title", "Glitch title", "Titles", "A bold title that tears and splits color, over scanlines.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=4\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Title size=180 bold=true color=#ffffff\n"
		"fx_glitch amount=90 bands=18 speed=12\n"
		"fx_rgb_split distance=8\n"
		"fx_scanlines\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=36 color={color}\n"
		"property_set property=position value=960,700" },
	{ "end_card", "End card", "Titles", "A closing card with a thank-you line and a call to action in a rounded bar.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Thanks size=110 bold=true color=#ffffff\n"
		"property_set property=position value=960,440\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.7 value=100\n"
		"layer_add_shape name=Button shape=rectangle width=520 height=96 roundness=12 color={color}\n"
		"property_set property=position value=960,640\n"
		"key_add property=scale time=0.5 value=80\n"
		"key_add property=scale time=1 value=100 ease=ease\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=1 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Action size=40 bold=true color=#14181d\n"
		"property_set property=position value=960,654\n"
		"key_add property=opacity time=0.8 value=0\n"
		"key_add property=opacity time=1.2 value=100" },
	{ "story_title", "Story title", "Social", "A vertical 1080 x 1920 title for stories and shorts, over a four-color blend.",
		"comp_create name=\"{comp}\" width=1080 height=1920 rate=30 duration=5\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_four_color top_left={color} bottom_right={background}\n"
		"fx_fractal_noise amount=20 size=220 speed=0.15\n"
		"layer_add_text text=\"{title}\" name=Title size=140 bold=true color=#ffffff\n"
		"property_set property=position value=540,860\n"
		"key_add property=position time=0 value=540,960\n"
		"key_add property=position time=0.8 value=540,860 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.6 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=52 color=#ffffff\n"
		"property_set property=position value=540,1010\n"
		"key_add property=opacity time=0.6 value=0\n"
		"key_add property=opacity time=1.2 value=100" },
	{ "logo_reveal", "Logo reveal", "Logos", "A glowing disc grows in and the name fades up beneath it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=4\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Mark shape=ellipse width=280 color={color}\n"
		"property_set property=position value=960,460\n"
		"key_add property=scale time=0 value=0\n"
		"key_add property=scale time=1 value=100 ease=ease\n"
		"fx_glow radius=60\n"
		"layer_set motion_blur=true\n"
		"layer_add_text text=\"{title}\" name=Name size=96 bold=true color=#ffffff\n"
		"property_set property=position value=960,720\n"
		"key_add property=opacity time=0.8 value=0\n"
		"key_add property=opacity time=1.6 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Line size=34 color=#a3aab2\n"
		"property_set property=position value=960,800\n"
		"key_add property=opacity time=1.2 value=0\n"
		"key_add property=opacity time=2 value=100" },
	{ "callout", "Callout", "Callouts", "A dot, a line and a label, for pointing at something in the frame.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Dot shape=ellipse width=28 color={color}\n"
		"property_set property=position value=700,620\n"
		"key_add property=scale time=0 value=0\n"
		"key_add property=scale time=0.3 value=100 ease=ease\n"
		"layer_add_shape name=Line shape=rectangle width=300 height=4 color={color}\n"
		"property_set property=position value=864,620\n"
		"key_add property=scale time=0.2 value=0,100\n"
		"key_add property=scale time=0.6 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Label size=44 bold=true color=#ffffff align=left\n"
		"property_set property=position value=1034,606\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=0.9 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Detail size=28 color=#a3aab2 align=left\n"
		"property_set property=position value=1034,652\n"
		"key_add property=opacity time=0.6 value=0\n"
		"key_add property=opacity time=1 value=100" },
	{ "gradient_drift", "Gradient drift", "Backgrounds", "A slow four-color blend with soft clouds moving through it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_four_color top_left={color} bottom_right={background}\n"
		"fx_fractal_noise amount=30 size=260 speed=0.12" },
	{ "cloud_field", "Cloud field", "Backgrounds", "Drifting clouds tinted between the background color and the accent.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color=#808080\n"
		"fx_fractal_noise size=200 contrast=180 speed=0.2\n"
		"fx_tint dark={background} light={color}" },
	{ "stripe_wall", "Stripe wall", "Backgrounds", "Diagonal two-color stripes that slowly turn.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_stripes first={color} second={background} width=48\n"
		"key_add property=fx1.angle time=0 value=30\n"
		"key_add property=fx1.angle time=10 value=60" },
	{ "cell_drift", "Cell drift", "Backgrounds", "An organic cell pattern that keeps moving, with a dark vignette.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_cells inner={background} outer={color} size=90 speed=0.25\n"
		"fx_vignette" },
	{ "lower_third_line", "Lower third, line", "Titles", "A thin accent line with a left-aligned name and role beside it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Line shape=rectangle width=6 height=96 color={color}\n"
		"property_set property=position value=200,904\n"
		"key_add property=scale time=0 value=100,0\n"
		"key_add property=scale time=0.4 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Title size=48 bold=true color=#ffffff align=left\n"
		"property_set property=position value=232,892\n"
		"key_add property=opacity time=0.2 value=0\n"
		"key_add property=opacity time=0.6 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=28 color=#a3aab2 align=left\n"
		"property_set property=position value=232,936\n"
		"key_add property=opacity time=0.35 value=0\n"
		"key_add property=opacity time=0.75 value=100" },
	{ "lower_third_box", "Lower third, box", "Titles", "A dark rounded box with an accent block, a name and a line under it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Box shape=rectangle width=720 height=120 roundness=6 color=#14181d\n"
		"property_set property=position value=480,900\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.4 value=100\n"
		"layer_add_shape name=Block shape=rectangle width=120 height=120 roundness=6 color={color}\n"
		"property_set property=position value=180,900\n"
		"key_add property=scale time=0 value=0\n"
		"key_add property=scale time=0.4 value=100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Title size=44 bold=true color=#ffffff align=left\n"
		"property_set property=position value=268,890\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=0.7 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=26 color={color} align=left\n"
		"property_set property=position value=268,932\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.8 value=100" },
	{ "sale_banner", "Sale banner", "Promo", "A loud headline between two striped bars, with a line of detail under it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_solid name=Top width=1920 height=80 color={color}\n"
		"property_set property=position value=960,40\n"
		"fx_stripes first={color} second={background} width=30\n"
		"layer_add_solid name=Bottom width=1920 height=80 color={color}\n"
		"property_set property=position value=960,1040\n"
		"fx_stripes first={color} second={background} width=30\n"
		"layer_add_text text=\"{title}\" name=Headline size=220 bold=true color={color}\n"
		"property_set property=position value=960,540\n"
		"key_add property=scale time=0 value=60\n"
		"key_add property=scale time=0.5 value=100 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.4 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Detail size=48 color=#ffffff\n"
		"property_set property=position value=960,720\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=1 value=100" },
	{ "coming_soon", "Coming soon", "Promo", "A glowing headline that fades up with a date or note below a thin rule.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Headline size=140 bold=true color={color}\n"
		"property_set property=position value=960,500\n"
		"fx_glow radius=40\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=1 value=100\n"
		"layer_add_shape name=Rule shape=rectangle width=240 height=4 color=#ffffff\n"
		"property_set property=position value=960,600\n"
		"key_add property=scale time=0.6 value=0,100\n"
		"key_add property=scale time=1.3 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=Note size=40 color=#ffffff\n"
		"property_set property=position value=960,670\n"
		"key_add property=opacity time=1 value=0\n"
		"key_add property=opacity time=1.6 value=100" },
	{ "price_tag", "Price tag", "Promo", "A round badge that pops in at the upper right with a price and a note.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Badge shape=ellipse width=360 color={color}\n"
		"property_set property=position value=1560,300\n"
		"key_add property=scale time=0 value=0\n"
		"key_add property=scale time=0.3 value=112 ease=ease\n"
		"key_add property=scale time=0.5 value=100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Price size=88 bold=true color=#14181d\n"
		"property_set property=position value=1560,312\n"
		"key_add property=opacity time=0.25 value=0\n"
		"key_add property=opacity time=0.5 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Note size=30 color=#14181d\n"
		"property_set property=position value=1560,372\n"
		"key_add property=opacity time=0.35 value=0\n"
		"key_add property=opacity time=0.6 value=100" },
	{ "steps", "Three steps", "Lists", "Three numbered discs joined by a line, with a heading above and a note below.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Heading size=84 bold=true color=#ffffff\n"
		"property_set property=position value=960,280\n"
		"layer_add_shape name=Track shape=rectangle width=800 height=6 color=#6b737c\n"
		"property_set property=position value=960,560\n"
		"key_add property=scale time=0.2 value=0,100\n"
		"key_add property=scale time=1.2 value=100,100 ease=ease\n"
		"layer_add_shape name=One shape=ellipse width=120 color={color}\n"
		"property_set property=position value=560,560\n"
		"key_add property=scale time=0.2 value=0\n"
		"key_add property=scale time=0.5 value=100 ease=ease\n"
		"layer_add_text text=1 name=First size=64 bold=true color=#14181d\n"
		"property_set property=position value=560,582\n"
		"layer_add_shape name=Two shape=ellipse width=120 color={color}\n"
		"property_set property=position value=960,560\n"
		"key_add property=scale time=0.6 value=0\n"
		"key_add property=scale time=0.9 value=100 ease=ease\n"
		"layer_add_text text=2 name=Second size=64 bold=true color=#14181d\n"
		"property_set property=position value=960,582\n"
		"key_add property=opacity time=0.6 value=0\n"
		"key_add property=opacity time=0.9 value=100\n"
		"layer_add_shape name=Three shape=ellipse width=120 color={color}\n"
		"property_set property=position value=1360,560\n"
		"key_add property=scale time=1 value=0\n"
		"key_add property=scale time=1.3 value=100 ease=ease\n"
		"layer_add_text text=3 name=Third size=64 bold=true color=#14181d\n"
		"property_set property=position value=1360,582\n"
		"key_add property=opacity time=1 value=0\n"
		"key_add property=opacity time=1.3 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Note size=40 color=#a3aab2\n"
		"property_set property=position value=960,800" },
	{ "letterbox", "Letterbox bars", "Frames", "Two black bars that slide in from the top and bottom for a wide-screen look.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Upper width=1920 height=140 color=#000000\n"
		"key_add property=position time=0 value=960,-70\n"
		"key_add property=position time=0.6 value=960,70 ease=ease\n"
		"layer_add_solid name=Lower width=1920 height=140 color=#000000\n"
		"key_add property=position time=0 value=960,1150\n"
		"key_add property=position time=0.6 value=960,1010 ease=ease" },
	{ "frame_border", "Frame border", "Frames", "A thin accent border that draws itself around the picture.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Top width=1800 height=6 color={color}\n"
		"property_set property=position value=960,60\n"
		"key_add property=scale time=0 value=0,100\n"
		"key_add property=scale time=0.6 value=100,100 ease=ease\n"
		"layer_add_solid name=Bottom width=1800 height=6 color={color}\n"
		"property_set property=position value=960,1020\n"
		"key_add property=scale time=0 value=0,100\n"
		"key_add property=scale time=0.6 value=100,100 ease=ease\n"
		"layer_add_solid name=Left width=6 height=966 color={color}\n"
		"property_set property=position value=63,540\n"
		"key_add property=scale time=0.4 value=100,0\n"
		"key_add property=scale time=1 value=100,100 ease=ease\n"
		"layer_add_solid name=Right width=6 height=966 color={color}\n"
		"property_set property=position value=1857,540\n"
		"key_add property=scale time=0.4 value=100,0\n"
		"key_add property=scale time=1 value=100,100 ease=ease" },
	{ "color_wipe", "Color wipe", "Transitions", "Two colored panels sweep across the frame, one chasing the other.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=2\n"
		"layer_add_solid name=Second color={background}\n"
		"key_add property=position time=0.15 value=-960,540\n"
		"key_add property=position time=1.15 value=2880,540 ease=ease\n"
		"layer_set motion_blur=true\n"
		"layer_add_solid name=First color={color}\n"
		"key_add property=position time=0 value=-960,540\n"
		"key_add property=position time=1 value=2880,540 ease=ease\n"
		"layer_set motion_blur=true" },
	{ "split_doors", "Split doors", "Transitions", "Two halves that start closed and slide apart to reveal what is under them.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=2\n"
		"layer_add_solid name=Left width=960 height=1080 color={color}\n"
		"key_add property=position time=0.2 value=480,540\n"
		"key_add property=position time=1.2 value=-480,540 ease=ease\n"
		"layer_add_solid name=Right width=960 height=1080 color={color}\n"
		"key_add property=position time=0.2 value=1440,540\n"
		"key_add property=position time=1.2 value=2400,540 ease=ease" },
	{ "iris", "Iris", "Transitions", "A disc that covers the frame and shrinks to nothing at the center.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=2\n"
		"layer_add_shape name=Disc shape=ellipse width=2400 color={color}\n"
		"key_add property=scale time=0.1 value=100\n"
		"key_add property=scale time=1.3 value=0 ease=ease" },
	{ "square_post", "Square post", "Social", "A 1080 x 1080 post with a headline, a rule and a second line over a color blend.",
		"comp_create name=\"{comp}\" width=1080 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_four_color top_left={background} top_right={background} bottom_left={color} bottom_right={background}\n"
		"layer_add_text text=\"{title}\" name=Headline size=120 bold=true color=#ffffff\n"
		"property_set property=position value=540,480\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.6 value=100\n"
		"layer_add_shape name=Rule shape=rectangle width=200 height=8 color={color}\n"
		"property_set property=position value=540,580\n"
		"key_add property=scale time=0.3 value=0,100\n"
		"key_add property=scale time=0.9 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=Line size=44 color=#ffffff\n"
		"property_set property=position value=540,660\n"
		"key_add property=opacity time=0.6 value=0\n"
		"key_add property=opacity time=1.2 value=100" },
	{ "follow_card", "Follow card", "Social", "A vertical card with a round picture spot, a name and a follow button.",
		"comp_create name=\"{comp}\" width=1080 height=1920 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Picture shape=ellipse width=360 color=#6b737c stroke={color} stroke_width=10\n"
		"property_set property=position value=540,700\n"
		"key_add property=scale time=0 value=0\n"
		"key_add property=scale time=0.5 value=100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Name size=96 bold=true color=#ffffff\n"
		"property_set property=position value=540,1010\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.9 value=100\n"
		"layer_add_shape name=Button shape=rectangle width=440 height=110 roundness=12 color={color}\n"
		"property_set property=position value=540,1200\n"
		"key_add property=opacity time=0.7 value=0\n"
		"key_add property=opacity time=1.1 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Action size=48 bold=true color=#14181d\n"
		"property_set property=position value=540,1216\n"
		"key_add property=opacity time=0.8 value=0\n"
		"key_add property=opacity time=1.2 value=100" },
	{ "dot_grid", "Dot grid", "Backgrounds", "A calm grid of small dots with darkened corners.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_dots color={color} background={background} spacing=48 size=22\n"
		"fx_vignette" },
	{ "kaleido_bloom", "Kaleidoscope bloom", "Backgrounds", "Stripes folded into a slowly turning star.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_stripes first={color} second={background} width=40\n"
		"fx_kaleidoscope segments=10\n"
		"key_add property=fx2.angle time=0 value=0\n"
		"key_add property=fx2.angle time=10 value=72" },
	{ "halftone_wash", "Halftone wash", "Backgrounds", "A round glow of the accent color broken into print dots.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_radial_gradient inner={color} outer={background} radius=1100\n"
		"fx_halftone" },
	{ "number_badge", "Number badge", "Callouts", "A big figure in a disc with a label beside it, for stats and counts.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Disc shape=ellipse width=240 color={color}\n"
		"property_set property=position value=700,540\n"
		"key_add property=scale time=0 value=0\n"
		"key_add property=scale time=0.4 value=100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Figure size=96 bold=true color=#14181d\n"
		"property_set property=position value=700,573\n"
		"key_add property=opacity time=0.2 value=0\n"
		"key_add property=opacity time=0.5 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Label size=56 color=#ffffff align=left\n"
		"property_set property=position value=860,559\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.9 value=100" },
	{ "highlight_box", "Highlight box", "Callouts", "An outlined box that draws attention to an area, with a tag above it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Box shape=rectangle width=600 height=360 roundness=6 color=#00000000 stroke={color} stroke_width=6\n"
		"property_set property=position value=960,560\n"
		"key_add property=scale time=0 value=90\n"
		"key_add property=scale time=0.4 value=100 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.3 value=100\n"
		"layer_add_shape name=Tag shape=rectangle width=280 height=56 roundness=6 color={color}\n"
		"property_set property=position value=800,340\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=0.6 value=100\n"
		"layer_add_text text=\"{title}\" name=Label size=30 bold=true color=#14181d\n"
		"property_set property=position value=800,350\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.7 value=100" }
};

const int32_t templates::design_count = static_cast < int32_t > ( sizeof ( designs ) / sizeof ( designs [ 0 ] ) );

const templates::design* templates::library_find ( const char* name ) {
	for ( int32_t i = 0; i < design_count; i++ )
		if ( base::equal_loose ( designs [ i ].name, name ) || base::equal_loose ( designs [ i ].title, name ) )
			return &designs [ i ];

	return nullptr;
}

void templates::library_fill ( const design& from, const choices& with, base::writer& out ) {
	for ( const char* at = from.script; *at; at++ ) {
		if ( *at != '{' ) {
			out.add ( at, 1 );

			continue;
		}

		if ( base::starts ( at, "{comp}" ) )
			out.add ( with.comp );
		else if ( base::starts ( at, "{title}" ) )
			out.add ( with.title );
		else if ( base::starts ( at, "{subtitle}" ) )
			out.add ( with.subtitle );
		else if ( base::starts ( at, "{color}" ) )
			out.add ( with.color );
		else if ( base::starts ( at, "{background}" ) )
			out.add ( with.background );

		while ( *at && *at != '}' )
			at++;

		if ( !*at )
			break;
	}
}