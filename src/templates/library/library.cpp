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
		"key_add property=opacity time=0.7 value=100" },
	{ "sunburst_spin", "Sunburst spin", "Backgrounds", "Two-tone rays turning slowly around the center.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_sunburst first={color} second={background} rays=18 speed=12\n"
		"fx_vignette" },
	{ "plasma_flow", "Plasma flow", "Backgrounds", "Slow bands of shifting color, softened and darkened at the edges.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_plasma size=160 speed=0.08\n"
		"fx_gaussian_blur radius=40\n"
		"fx_color_vignette color={background} amount=80 size=30" },
	{ "star_sky", "Star sky", "Backgrounds", "A dark sky of small twinkling stars.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_starfield stars=#ffffff sky={background} spacing=36 twinkle=0.6" },
	{ "ring_pulse", "Ring pulse", "Backgrounds", "Rings flowing outward from the center.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_rings first={color} second={background} width=70 speed=0.4\n"
		"fx_color_vignette color={background} amount=90 size=20" },
	{ "spiral_spin", "Spiral spin", "Backgrounds", "A turning spiral in the accent and background colors.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_spiral first={color} second={background} arms=4 tightness=140 speed=0.15" },
	{ "test_bars", "Test bars", "Backgrounds", "Television color bars with a gray ramp, for leaders and slates.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Bars color=#ffffff\n"
		"fx_color_bars" },
	{ "three_tone", "Three-tone wash", "Backgrounds", "A diagonal blend through three colors with a little grain.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_gradient_three start={background} middle={color} end={background} angle=35\n"
		"fx_noise" },
	{ "engraved_clouds", "Engraved clouds", "Backgrounds", "Drifting clouds redrawn as ruled lines, like a banknote.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color=#808080\n"
		"fx_fractal_noise size=260 contrast=200 speed=0.1\n"
		"fx_engrave ink={color} paper={background} spacing=10" },
	{ "old_monitor", "Old monitor", "Backgrounds", "A glowing grid seen through a curved, scanlined screen.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Backdrop color={background}\n"
		"fx_grid color={color} size=80 width=2\n"
		"fx_glow radius=20\n"
		"fx_crt" },
	{ "title_wipe", "Title wipe", "Titles", "A centered title revealed by a wipe, with a second line under it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Title size=140 bold=true color=#ffffff\n"
		"property_set property=position value=960,540\n"
		"transition_add kind=linear_wipe at=in seconds=0.8\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=40 color={color}\n"
		"property_set property=position value=960,640\n"
		"key_add property=opacity time=0.7 value=0\n"
		"key_add property=opacity time=1.2 value=100" },
	{ "shadow_title", "Long-shadow title", "Titles", "A bold title casting a long flat shadow.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={color}\n"
		"layer_add_text text=\"{title}\" name=Title size=180 bold=true color=#ffffff\n"
		"property_set property=position value=960,560\n"
		"fx_long_shadow length=260 opacity=35\n"
		"key_add property=scale time=0 value=85\n"
		"key_add property=scale time=0.6 value=100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=40 color=#14181d\n"
		"property_set property=position value=960,720" },
	{ "neon_title", "Neon title", "Titles", "A glowing title in the accent color that flickers on.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Title size=170 bold=true color={color}\n"
		"property_set property=position value=960,560\n"
		"fx_glow radius=50\n"
		"key_add property=opacity time=0 value=0 ease=hold\n"
		"key_add property=opacity time=0.2 value=100 ease=hold\n"
		"key_add property=opacity time=0.3 value=20 ease=hold\n"
		"key_add property=opacity time=0.45 value=100 ease=hold\n"
		"layer_add_text text=\"{subtitle}\" name=Subtitle size=36 color=#a3aab2\n"
		"property_set property=position value=960,700" },
	{ "stamp", "Stamp", "Titles", "A tilted, outlined label that thumps into place.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=4\n"
		"layer_add_shape name=Frame shape=rectangle width=760 height=220 roundness=12 color=#00000000 stroke={color} stroke_width=12\n"
		"property_set property=rotation value=-6\n"
		"key_add property=scale time=0 value=160\n"
		"key_add property=scale time=0.25 value=100 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.15 value=100\n"
		"layer_add_text text=\"{title}\" name=Word size=130 bold=true color={color}\n"
		"property_set property=position value=960,584\n"
		"property_set property=rotation value=-6\n"
		"key_add property=scale time=0 value=160\n"
		"key_add property=scale time=0.25 value=100 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.15 value=100" },
	{ "two_line_title", "Two-line title", "Titles", "A small line over a large one, sliding in from opposite sides.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{subtitle}\" name=Over size=48 color={color}\n"
		"key_add property=position time=0 value=760,450\n"
		"key_add property=position time=0.6 value=960,450 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.5 value=100\n"
		"layer_add_text text=\"{title}\" name=Main size=160 bold=true color=#ffffff\n"
		"key_add property=position time=0.1 value=1160,600\n"
		"key_add property=position time=0.7 value=960,600 ease=ease\n"
		"key_add property=opacity time=0.1 value=0\n"
		"key_add property=opacity time=0.6 value=100" },
	{ "new_badge", "New badge", "Promo", "A turning starburst badge with a short word in the middle.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Burst shape=star width=420 points=16 color={color}\n"
		"property_set property=inner value=82\n"
		"property_set property=position value=1500,300\n"
		"key_add property=rotation time=0 value=0\n"
		"key_add property=rotation time=5 value=90\n"
		"key_add property=scale time=0 value=0\n"
		"key_add property=scale time=0.4 value=100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Word size=90 bold=true color=#14181d\n"
		"property_set property=position value=1500,330\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=0.6 value=100" },
	{ "ribbon", "Ribbon", "Promo", "A band across the top corner of the frame with a short message.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Band shape=rectangle width=900 height=90 color={color}\n"
		"property_set property=position value=1620,230\n"
		"property_set property=rotation value=35\n"
		"key_add property=scale time=0 value=0,100\n"
		"key_add property=scale time=0.5 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Message size=46 bold=true color=#14181d\n"
		"property_set property=position value=1620,246\n"
		"property_set property=rotation value=35\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.8 value=100" },
	{ "big_number", "Big number", "Promo", "A huge figure with a line of explanation, for discounts and stats.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Figure size=380 bold=true color={color}\n"
		"property_set property=position value=960,620\n"
		"key_add property=scale time=0 value=70\n"
		"key_add property=scale time=0.5 value=100 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.4 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Line size=52 color=#ffffff\n"
		"property_set property=position value=960,800\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=1 value=100" },
	{ "two_columns", "Two columns", "Lists", "Two headings side by side with a divider, for comparisons.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Divider shape=rectangle width=4 height=520 color=#6b737c\n"
		"key_add property=scale time=0 value=100,0\n"
		"key_add property=scale time=0.6 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Left size=72 bold=true color=#ffffff\n"
		"property_set property=position value=520,560\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=0.8 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Right size=72 bold=true color={color}\n"
		"property_set property=position value=1400,560\n"
		"key_add property=opacity time=0.6 value=0\n"
		"key_add property=opacity time=1.1 value=100" },
	{ "checklist", "Checklist", "Lists", "A heading over three rows that tick in one after another.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Heading size=80 bold=true color=#ffffff align=left\n"
		"property_set property=position value=520,300\n"
		"layer_add_shape name=Tick1 shape=rectangle width=56 height=56 roundness=8 color={color}\n"
		"property_set property=position value=550,470\n"
		"key_add property=scale time=0.4 value=0\n"
		"key_add property=scale time=0.7 value=100 ease=ease\n"
		"layer_add_shape name=Row1 shape=rectangle width=700 height=20 roundness=8 color=#6b737c\n"
		"property_set property=position value=980,470\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=0.8 value=100\n"
		"layer_add_shape name=Tick2 shape=rectangle width=56 height=56 roundness=8 color={color}\n"
		"property_set property=position value=550,600\n"
		"key_add property=scale time=0.9 value=0\n"
		"key_add property=scale time=1.2 value=100 ease=ease\n"
		"layer_add_shape name=Row2 shape=rectangle width=560 height=20 roundness=8 color=#6b737c\n"
		"property_set property=position value=910,600\n"
		"key_add property=opacity time=1 value=0\n"
		"key_add property=opacity time=1.3 value=100\n"
		"layer_add_shape name=Tick3 shape=rectangle width=56 height=56 roundness=8 color={color}\n"
		"property_set property=position value=550,730\n"
		"key_add property=scale time=1.4 value=0\n"
		"key_add property=scale time=1.7 value=100 ease=ease\n"
		"layer_add_shape name=Row3 shape=rectangle width=640 height=20 roundness=8 color=#6b737c\n"
		"property_set property=position value=950,730\n"
		"key_add property=opacity time=1.5 value=0\n"
		"key_add property=opacity time=1.8 value=100" },
	{ "polaroid", "Photo card", "Frames", "A white card with a picture area and a caption, tilted slightly.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Card shape=rectangle width=620 height=740 roundness=6 color=#f2ede0\n"
		"property_set property=rotation value=-4\n"
		"fx_drop_shadow\n"
		"key_add property=scale time=0 value=85\n"
		"key_add property=scale time=0.5 value=100 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.4 value=100\n"
		"layer_add_shape name=Picture shape=rectangle width=540 height=540 color={color}\n"
		"property_set property=position value=953,484\n"
		"property_set property=rotation value=-4\n"
		"key_add property=opacity time=0.2 value=0\n"
		"key_add property=opacity time=0.6 value=100\n"
		"layer_add_text text=\"{title}\" name=Caption size=44 color=#14181d\n"
		"property_set property=position value=982,850\n"
		"property_set property=rotation value=-4\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.8 value=100" },
	{ "split_screen", "Split screen", "Frames", "Two color halves with a divider and a label on each side.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Left width=960 height=1080 color={background}\n"
		"property_set property=position value=480,540\n"
		"layer_add_solid name=Right width=960 height=1080 color={color}\n"
		"key_add property=position time=0 value=2400,540\n"
		"key_add property=position time=0.6 value=1440,540 ease=ease\n"
		"layer_add_text text=\"{title}\" name=First size=90 bold=true color=#ffffff\n"
		"property_set property=position value=480,570\n"
		"layer_add_text text=\"{subtitle}\" name=Second size=90 bold=true color=#14181d\n"
		"property_set property=position value=1440,570\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=0.9 value=100" },
	{ "soft_frame", "Soft frame", "Frames", "An adjustment layer that fades the corners of everything under it to the background color.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Sample color={color}\n"
		"layer_add_adjustment name=Frame\n"
		"fx_color_vignette color={background} amount=90 size=35" },
	{ "blinds_out", "Blinds out", "Transitions", "A color panel that leaves in turning strips.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=2\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_blinds width=90\n"
		"key_add property=fx1.progress time=0.2 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100 ease=ease" },
	{ "checker_out", "Checker out", "Transitions", "A color panel that leaves square by square.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=2\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_checker_wipe size=120\n"
		"key_add property=fx1.progress time=0.2 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100" },
	{ "clock_wipe", "Clock wipe", "Transitions", "A color panel swept away like a clock hand going around.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=2\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_radial_wipe\n"
		"key_add property=fx1.progress time=0.2 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100 ease=ease" },
	{ "dissolve_out", "Block dissolve out", "Transitions", "A color panel that crumbles away in blocks.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=2\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_dissolve size=40\n"
		"key_add property=fx1.progress time=0.2 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100" },
	{ "story_poll", "Story poll", "Social", "A vertical question card with two answer buttons.",
		"comp_create name=\"{comp}\" width=1080 height=1920 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Question size=100 bold=true color=#ffffff\n"
		"property_set property=position value=540,760\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.5 value=100\n"
		"layer_add_shape name=Yes shape=rectangle width=400 height=130 roundness=12 color={color}\n"
		"property_set property=position value=310,1040\n"
		"key_add property=scale time=0.4 value=0\n"
		"key_add property=scale time=0.8 value=100 ease=ease\n"
		"layer_add_text text=Yes name=YesWord size=56 bold=true color=#14181d\n"
		"property_set property=position value=310,1058\n"
		"key_add property=opacity time=0.6 value=0\n"
		"key_add property=opacity time=0.9 value=100\n"
		"layer_add_shape name=No shape=rectangle width=400 height=130 roundness=12 color=#6b737c\n"
		"property_set property=position value=770,1040\n"
		"key_add property=scale time=0.55 value=0\n"
		"key_add property=scale time=0.95 value=100 ease=ease\n"
		"layer_add_text text=No name=NoWord size=56 bold=true color=#ffffff\n"
		"property_set property=position value=770,1058\n"
		"key_add property=opacity time=0.75 value=0\n"
		"key_add property=opacity time=1.05 value=100" },
	{ "handle_tag", "Handle tag", "Social", "A rounded tag in the corner with an account name.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Tag shape=rectangle width=460 height=84 roundness=12 color=#14181d\n"
		"property_set property=position value=310,980\n"
		"key_add property=position time=0 value=-240,980\n"
		"key_add property=position time=0.5 value=310,980 ease=ease\n"
		"layer_add_shape name=Dot shape=ellipse width=44 color={color}\n"
		"property_set property=position value=130,980\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.7 value=100\n"
		"layer_add_text text=\"{title}\" name=Handle size=38 bold=true color=#ffffff align=left\n"
		"property_set property=position value=172,993\n"
		"key_add property=opacity time=0.45 value=0\n"
		"key_add property=opacity time=0.8 value=100" },
	{ "count_three", "Three, two, one", "Countdowns", "A three-second countdown inside a ring.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=3\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Ring shape=ellipse width=460 color=#00000000 stroke={color} stroke_width=14\n"
		"key_add property=scale time=0 value=90\n"
		"key_add property=scale time=3 value=110\n"
		"layer_add_text text=3 name=Three size=280 bold=true color=#ffffff\n"
		"property_set property=position value=960,636\n"
		"layer_set in=0 out=1\n"
		"layer_add_text text=2 name=Two size=280 bold=true color=#ffffff\n"
		"property_set property=position value=960,636\n"
		"layer_set in=1 out=2\n"
		"layer_add_text text=1 name=One size=280 bold=true color=#ffffff\n"
		"property_set property=position value=960,636\n"
		"layer_set in=2 out=3" },
	{ "intro_bumper", "Intro bumper", "Countdowns", "Two bars sweep across and leave a short title behind.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=3\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Title size=150 bold=true color=#ffffff\n"
		"property_set property=position value=960,590\n"
		"key_add property=opacity time=0.5 value=0 ease=hold\n"
		"key_add property=opacity time=0.55 value=100 ease=hold\n"
		"layer_add_solid name=Second color=#ffffff\n"
		"key_add property=position time=0.1 value=-960,540\n"
		"key_add property=position time=1.1 value=2880,540 ease=ease\n"
		"layer_set motion_blur=true\n"
		"layer_add_solid name=First color={color}\n"
		"key_add property=position time=0 value=-960,540\n"
		"key_add property=position time=1 value=2880,540 ease=ease\n"
		"layer_set motion_blur=true" },
	{ "circle_mark", "Circle mark", "Callouts", "A ring that pulses around a spot, with a label under it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Ring shape=ellipse width=260 color=#00000000 stroke={color} stroke_width=8\n"
		"expression_set property=scale expression=\"100 + Math.sin(time * 4) * 6\"\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.4 value=100\n"
		"layer_add_text text=\"{title}\" name=Label size=40 bold=true color=#ffffff\n"
		"property_set property=position value=960,740\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=0.7 value=100" },
	{ "spot_focus", "Spot focus", "Callouts", "Darkens everything except a soft circle, to point at one thing.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Sample color={color}\n"
		"layer_add_adjustment name=Focus\n"
		"fx_spotlight radius=260 softness=160 darkness=85\n"
		"key_add property=fx1.darkness time=0 value=0\n"
		"key_add property=fx1.darkness time=0.6 value=85 ease=ease" },
	{ "chapter_card", "Chapter card", "Titles", "A chapter number over a title, with a rule that grows between them.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=4\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{subtitle}\" name=Chapter size=40 bold=true color={color}\n"
		"property_set property=position value=960,452\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.5 value=100\n"
		"layer_add_shape name=Rule shape=rectangle width=360 height=4 color={color}\n"
		"property_set property=position value=960,500\n"
		"key_add property=scale time=0.2 value=0,100\n"
		"key_add property=scale time=0.9 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Title size=110 bold=true color=#ffffff\n"
		"property_set property=position value=960,640\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=1.1 value=100\n"
		"key_add property=position time=0.5 value=960,670\n"
		"key_add property=position time=1.1 value=960,640 ease=ease" },
	{ "date_stamp", "Date stamp", "Titles", "A small place and date in the upper left, the way a documentary opens a scene.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Tick shape=rectangle width=6 height=84 color={color}\n"
		"property_set property=position value=123,150\n"
		"key_add property=scale time=0 value=100,0\n"
		"key_add property=scale time=0.4 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Place size=44 bold=true color=#ffffff\n"
		"property_set property=position value=320,140\n"
		"key_add property=opacity time=0.2 value=0\n"
		"key_add property=opacity time=0.7 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Date size=28 color=#c8ced6\n"
		"property_set property=position value=320,186\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.9 value=100" },
	{ "credit_roll", "Credit roll", "Titles", "A heading and a line of names that rise through the frame.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=8\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{subtitle}\" name=Role size=34 color={color}\n"
		"key_add property=position time=0 value=960,1160\n"
		"key_add property=position time=8 value=960,-140\n"
		"layer_add_text text=\"{title}\" name=Name size=64 bold=true color=#ffffff\n"
		"key_add property=position time=0 value=960,1240\n"
		"key_add property=position time=8 value=960,-60" },
	{ "ruled_title", "Ruled title", "Titles", "A title held between two rules that open from the middle.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Upper shape=rectangle width=900 height=4 color={color}\n"
		"property_set property=position value=960,450\n"
		"key_add property=scale time=0 value=0,100\n"
		"key_add property=scale time=0.7 value=100,100 ease=ease\n"
		"layer_add_shape name=Lower shape=rectangle width=900 height=4 color={color}\n"
		"property_set property=position value=960,640\n"
		"key_add property=scale time=0 value=0,100\n"
		"key_add property=scale time=0.7 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Title size=120 bold=true color=#ffffff\n"
		"property_set property=position value=960,584\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=1 value=100" },
	{ "corner_tag", "Corner tag", "Titles", "A small label that drops in at the upper right and stays.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Plate shape=rectangle width=320 height=64 color={color}\n"
		"key_add property=position time=0 value=1700,-40\n"
		"key_add property=position time=0.5 value=1700,92 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Label size=30 bold=true color=#14181d\n"
		"key_add property=position time=0 value=1700,-30\n"
		"key_add property=position time=0.5 value=1700,102 ease=ease" },
	{ "discount_burst", "Discount burst", "Promo", "A disc that pops in with a big figure and a line under it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=4\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Disc shape=ellipse width=520 color={color}\n"
		"key_add property=scale time=0 value=0,0\n"
		"key_add property=scale time=0.35 value=112,112 ease=ease\n"
		"key_add property=scale time=0.55 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Figure size=170 bold=true color=#14181d\n"
		"property_set property=position value=960,580\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=0.6 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Line size=40 bold=true color=#14181d\n"
		"property_set property=position value=960,668\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=0.8 value=100" },
	{ "launch_date", "Launch date", "Promo", "A product name with the day it arrives on a bar underneath.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Name size=140 bold=true color=#ffffff\n"
		"property_set property=position value=960,520\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.6 value=100\n"
		"layer_add_shape name=Bar shape=rectangle width=560 height=76 color={color}\n"
		"property_set property=position value=960,650\n"
		"key_add property=scale time=0.5 value=0,100\n"
		"key_add property=scale time=1 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=Day size=38 bold=true color=#14181d\n"
		"property_set property=position value=960,663\n"
		"key_add property=opacity time=0.9 value=0\n"
		"key_add property=opacity time=1.3 value=100" },
	{ "bullet_three", "Three bullets", "Lists", "A heading and three marked lines that arrive one after another.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Heading size=84 bold=true color=#ffffff\n"
		"property_set property=position value=960,290\n"
		"layer_add_shape name=\"Mark one\" shape=ellipse width=28 color={color}\n"
		"property_set property=position value=620,470\n"
		"key_add property=scale time=0.5 value=0,0\n"
		"key_add property=scale time=0.8 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=\"Line one\" size=48 color=#ffffff\n"
		"property_set property=position value=960,486\n"
		"key_add property=opacity time=0.6 value=0\n"
		"key_add property=opacity time=1 value=100\n"
		"layer_add_shape name=\"Mark two\" shape=ellipse width=28 color={color}\n"
		"property_set property=position value=620,610\n"
		"key_add property=scale time=1.3 value=0,0\n"
		"key_add property=scale time=1.6 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=\"Line two\" size=48 color=#ffffff\n"
		"property_set property=position value=960,626\n"
		"key_add property=opacity time=1.4 value=0\n"
		"key_add property=opacity time=1.8 value=100\n"
		"layer_add_shape name=\"Mark three\" shape=ellipse width=28 color={color}\n"
		"property_set property=position value=620,750\n"
		"key_add property=scale time=2.1 value=0,0\n"
		"key_add property=scale time=2.4 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=\"Line three\" size=48 color=#ffffff\n"
		"property_set property=position value=960,766\n"
		"key_add property=opacity time=2.2 value=0\n"
		"key_add property=opacity time=2.6 value=100" },
	{ "versus", "Versus", "Lists", "Two sides slide in from the edges and meet at a mark in the middle.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Left color={color} width=960 height=1080\n"
		"key_add property=position time=0 value=-480,540\n"
		"key_add property=position time=0.6 value=480,540 ease=ease\n"
		"layer_add_solid name=Right color={background} width=960 height=1080\n"
		"key_add property=position time=0 value=2400,540\n"
		"key_add property=position time=0.6 value=1440,540 ease=ease\n"
		"layer_add_text text=\"{title}\" name=\"Left name\" size=64 bold=true color=#14181d\n"
		"property_set property=position value=440,562\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=0.9 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=\"Right name\" size=64 bold=true color=#ffffff\n"
		"property_set property=position value=1480,562\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=0.9 value=100\n"
		"layer_add_shape name=Mark shape=ellipse width=150 color=#ffffff\n"
		"key_add property=scale time=0.7 value=0,0\n"
		"key_add property=scale time=1 value=100,100 ease=ease\n"
		"layer_add_text text=VS name=Versus size=56 bold=true color=#14181d\n"
		"property_set property=position value=960,560\n"
		"key_add property=opacity time=0.9 value=0\n"
		"key_add property=opacity time=1.1 value=100" },
	{ "underline_mark", "Underline mark", "Callouts", "A line draws itself under a spot and a label fades in above it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Line shape=rectangle width=420 height=8 color={color}\n"
		"property_set property=position value=960,600\n"
		"key_add property=scale time=0 value=0,100\n"
		"key_add property=scale time=0.5 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Label size=44 bold=true color=#ffffff\n"
		"property_set property=position value=960,560\n"
		"key_add property=opacity time=0.3 value=0\n"
		"key_add property=opacity time=0.8 value=100" },
	{ "tooltip", "Tooltip", "Callouts", "A dot with a small card above it, for naming one thing in the picture.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Dot shape=ellipse width=36 color={color}\n"
		"property_set property=position value=960,640\n"
		"key_add property=scale time=0 value=0,0\n"
		"key_add property=scale time=0.3 value=100,100 ease=ease\n"
		"layer_add_shape name=Stem shape=rectangle width=4 height=90 color={color}\n"
		"property_set property=position value=960,578\n"
		"key_add property=scale time=0.2 value=100,0\n"
		"key_add property=scale time=0.5 value=100,100 ease=ease\n"
		"layer_add_shape name=Card shape=rectangle width=440 height=96 color=#14181d stroke={color} stroke_width=3\n"
		"property_set property=position value=960,484\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=0.8 value=100\n"
		"layer_add_text text=\"{title}\" name=Label size=38 bold=true color=#ffffff\n"
		"property_set property=position value=960,497\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=0.9 value=100" },
	{ "subscribe_bar", "Subscribe bar", "Social", "A strip along the bottom with a channel name and a button that pops.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"layer_add_shape name=Strip shape=rectangle width=1920 height=140 color=#14181d\n"
		"key_add property=position time=0 value=960,1150\n"
		"key_add property=position time=0.5 value=960,1010 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Channel size=48 bold=true color=#ffffff\n"
		"key_add property=position time=0 value=560,1166\n"
		"key_add property=position time=0.5 value=560,1026 ease=ease\n"
		"layer_add_shape name=Button shape=rectangle width=360 height=84 color={color}\n"
		"property_set property=position value=1560,1010\n"
		"key_add property=scale time=0.6 value=0,0\n"
		"key_add property=scale time=0.9 value=108,108 ease=ease\n"
		"key_add property=scale time=1.05 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=Action size=36 bold=true color=#14181d\n"
		"property_set property=position value=1560,1022\n"
		"key_add property=opacity time=0.8 value=0\n"
		"key_add property=opacity time=1.1 value=100" },
	{ "live_badge", "Live badge", "Social", "A badge with a beating dot in the upper left and a title beside it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"layer_add_shape name=Plate shape=rectangle width=200 height=68 color=#d63c3c\n"
		"property_set property=position value=180,110\n"
		"layer_add_shape name=Dot shape=ellipse width=22 color=#ffffff\n"
		"property_set property=position value=118,110\n"
		"expression_set property=opacity expression=\"60 + Math.sin(time * 6) * 40\"\n"
		"layer_add_text text=LIVE name=Live size=34 bold=true color=#ffffff\n"
		"property_set property=position value=200,122\n"
		"layer_add_text text=\"{title}\" name=Title size=38 bold=true color=#ffffff\n"
		"property_set property=position value=520,122\n"
		"key_add property=opacity time=0.2 value=0\n"
		"key_add property=opacity time=0.7 value=100" },
	{ "count_five", "Five to one", "Countdowns", "Five big figures, one a second, each inside a ring.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Ring shape=ellipse width=460 color=#00000000 stroke={color} stroke_width=10\n"
		"expression_set property=scale expression=\"100 + (time % 1) * 8\"\n"
		"layer_add_text text=5 name=Five size=260 bold=true color=#ffffff\n"
		"property_set property=position value=960,630\n"
		"layer_set in=0 out=1\n"
		"layer_add_text text=4 name=Four size=260 bold=true color=#ffffff\n"
		"property_set property=position value=960,630\n"
		"layer_set in=1 out=2\n"
		"layer_add_text text=3 name=Three size=260 bold=true color=#ffffff\n"
		"property_set property=position value=960,630\n"
		"layer_set in=2 out=3\n"
		"layer_add_text text=2 name=Two size=260 bold=true color=#ffffff\n"
		"property_set property=position value=960,630\n"
		"layer_set in=3 out=4\n"
		"layer_add_text text=1 name=One size=260 bold=true color=#ffffff\n"
		"property_set property=position value=960,630\n"
		"layer_set in=4 out=5" },
	{ "progress_bar", "Progress bar", "Countdowns", "A track along the bottom that fills over the length of the composition.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_shape name=Track shape=rectangle width=1920 height=12 color=#3a4048\n"
		"property_set property=position value=960,1074\n"
		"layer_add_solid name=Fill color={color} width=1920 height=12\n"
		"key_add property=position time=0 value=-960,1074\n"
		"key_add property=position time=10 value=960,1074\n"
		"layer_add_text text=\"{title}\" name=Label size=30 bold=true color=#ffffff\n"
		"property_set property=position value=960,1040" },
	{ "caption_strip", "Caption strip", "Frames", "A dark strip across the bottom that holds one line of text.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_shape name=Strip shape=rectangle width=1920 height=120 color=#14181d\n"
		"property_set property=position value=960,1020\n"
		"property_set property=opacity value=86\n"
		"layer_add_shape name=Edge shape=rectangle width=1920 height=4 color={color}\n"
		"property_set property=position value=960,960\n"
		"key_add property=scale time=0 value=0,100\n"
		"key_add property=scale time=0.6 value=100,100 ease=ease\n"
		"layer_add_text text=\"{title}\" name=Line size=42 color=#ffffff\n"
		"property_set property=position value=960,1034\n"
		"key_add property=opacity time=0.2 value=0\n"
		"key_add property=opacity time=0.7 value=100" },
	{ "slide_cover", "Slide cover", "Transitions", "A panel slides in from the left until it covers the frame.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1\n"
		"layer_add_solid name=Trail color=#ffffff\n"
		"key_add property=position time=0.08 value=-960,540\n"
		"key_add property=position time=0.88 value=960,540 ease=ease\n"
		"layer_add_solid name=Panel color={color}\n"
		"key_add property=position time=0 value=-960,540\n"
		"key_add property=position time=0.8 value=960,540 ease=ease\n"
		"layer_set motion_blur=true" },
	{ "flash_cut", "Flash cut", "Transitions", "A white flash that peaks at the middle, to hide a cut.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=0.6\n"
		"layer_add_solid name=Flash color=#ffffff\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.25 value=100 ease=ease\n"
		"key_add property=opacity time=0.6 value=0 ease=ease" },
	{ "logo_stack", "Logo stack", "Logos", "A disc drops in, then the name and a line under it rise into place.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_shape name=Disc shape=ellipse width=220 color={color}\n"
		"key_add property=position time=0 value=960,-160\n"
		"key_add property=position time=0.6 value=960,400 ease=ease\n"
		"layer_set motion_blur=true\n"
		"layer_add_text text=\"{title}\" name=Name size=110 bold=true color=#ffffff\n"
		"key_add property=position time=0.5 value=960,700\n"
		"key_add property=position time=1.1 value=960,660 ease=ease\n"
		"key_add property=opacity time=0.5 value=0\n"
		"key_add property=opacity time=1.1 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Line size=38 color=#c8ced6\n"
		"property_set property=position value=960,730\n"
		"key_add property=opacity time=1 value=0\n"
		"key_add property=opacity time=1.5 value=100" },
	{ "logo_sweep", "Logo sweep", "Logos", "A bright bar crosses the frame and the name appears behind it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=4\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Name size=160 bold=true color=#ffffff\n"
		"property_set property=position value=960,596\n"
		"key_add property=opacity time=0.38 value=0 ease=hold\n"
		"key_add property=opacity time=0.42 value=100 ease=hold\n"
		"layer_add_solid name=Bar color={color} width=260 height=1080\n"
		"key_add property=position time=0 value=-200,540\n"
		"key_add property=position time=1 value=2120,540 ease=ease\n"
		"layer_set motion_blur=true" },
	{ "extruded_title", "Extruded title", "Titles", "A title that grows a solid side, as if pushed out of the screen.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Title size=200 bold=true color={color}\n"
		"property_set property=position value=960,610\n"
		"fx_extrude depth=0 angle=45 shade=50\n"
		"key_add property=fx1.depth time=0.2 value=0\n"
		"key_add property=fx1.depth time=1.2 value=40 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.4 value=100" },
	{ "mirror_title", "Mirror title", "Titles", "A title standing on a glossy floor, with its reflection fading below.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Title size=180 bold=true color=#ffffff\n"
		"property_set property=position value=960,560\n"
		"fx_reflection floor=53 opacity=0 length=14\n"
		"key_add property=fx1.opacity time=0.5 value=0\n"
		"key_add property=fx1.opacity time=1.3 value=45 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.6 value=100\n"
		"layer_add_shape name=Floor shape=rectangle width=900 height=3 color={color}\n"
		"property_set property=position value=960,574\n"
		"key_add property=scale time=0.3 value=0,100\n"
		"key_add property=scale time=1 value=100,100 ease=ease" },
	{ "swing_title", "Swing title", "Titles", "A title that swings in from the side like a door closing.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Title size=170 bold=true color=#ffffff\n"
		"property_set property=position value=960,600\n"
		"fx_basic_3d swivel=85 tilt=0 distance=80\n"
		"key_add property=fx1.swivel time=0 value=85\n"
		"key_add property=fx1.swivel time=0.9 value=0 ease=ease\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.3 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Line size=44 color={color}\n"
		"property_set property=position value=960,700\n"
		"key_add property=opacity time=0.9 value=0\n"
		"key_add property=opacity time=1.4 value=100" },
	{ "cast_shadow_title", "Cast-shadow title", "Titles", "A title whose shadow sweeps round as a light passes overhead.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"comp_set background={color}\n"
		"layer_add_text text=\"{title}\" name=Title size=190 bold=true color=#14181d\n"
		"property_set property=position value=960,600\n"
		"fx_radial_shadow light=10,20 distance=10 opacity=30 softness=6\n"
		"key_add property=fx1.light time=0 value=10,20\n"
		"key_add property=fx1.light time=5 value=90,20" },
	{ "duotone_clouds", "Two-color clouds", "Backgrounds", "Slow clouds drawn in just two colors.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Clouds color=#808080\n"
		"fx_fractal_noise size=320 speed=0.15\n"
		"fx_duotone dark={background} light={color}" },
	{ "night_scope", "Night scope", "Backgrounds", "Grainy green noise, like looking through a night-vision sight.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=View color=#808080\n"
		"fx_fractal_noise size=220 speed=0.3\n"
		"fx_noise amount=18\n"
		"fx_night_vision gain=120\n"
		"fx_vignette" },
	{ "pastel_mist", "Pastel mist", "Backgrounds", "A soft wash of pale color.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Mist color=#808080\n"
		"fx_four_color\n"
		"fx_pastel amount=80" },
	{ "retro_screen", "Retro screen", "Backgrounds", "Moving blobs in the four greens of an old handheld.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"layer_add_solid name=Screen color=#808080\n"
		"fx_fractal_noise size=260 detail=2 speed=0.25\n"
		"fx_mosaic\n"
		"fx_four_shade" },
	{ "planet", "Planet", "Backgrounds", "A cloudy ball turning slowly in the dark.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=10\n"
		"comp_set background=#0b0e12\n"
		"layer_add_solid name=Surface color=#808080\n"
		"fx_fractal_noise size=240 contrast=220\n"
		"fx_duotone dark={background} light={color}\n"
		"fx_sphere radius=34 light=85\n"
		"key_add property=fx3.rotation time=0 value=0\n"
		"key_add property=fx3.rotation time=10 value=120" },
	{ "logo_globe", "Logo globe", "Logos", "A turning globe with the name beside it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=6\n"
		"comp_set background={background}\n"
		"layer_add_solid name=Globe color=#808080\n"
		"fx_stripes\n"
		"fx_duotone dark=#14181d light={color}\n"
		"fx_sphere center=30,50 radius=20 light=70\n"
		"key_add property=fx3.rotation time=0 value=0\n"
		"key_add property=fx3.rotation time=6 value=180\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.5 value=100\n"
		"layer_add_text text=\"{title}\" name=Name size=120 bold=true color=#ffffff\n"
		"property_set property=position value=1220,580\n"
		"key_add property=opacity time=0.4 value=0\n"
		"key_add property=opacity time=1 value=100" },
	{ "card_flip", "Card flip", "Transitions", "A colored card swings shut over the frame, edge first.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1\n"
		"layer_add_solid name=Card color={color}\n"
		"fx_basic_3d swivel=89 tilt=0 distance=60\n"
		"key_add property=fx1.swivel time=0 value=89\n"
		"key_add property=fx1.swivel time=0.8 value=0 ease=ease" },
	{ "offer_block", "Offer block", "Promo", "A solid, chunky figure with a line under it, for a price or a percent.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=4\n"
		"comp_set background={background}\n"
		"layer_add_text text=\"{title}\" name=Figure size=300 bold=true color={color}\n"
		"property_set property=position value=960,620\n"
		"fx_extrude depth=36 angle=60 shade=55\n"
		"key_add property=scale time=0 value=0,0\n"
		"key_add property=scale time=0.4 value=108,108 ease=ease\n"
		"key_add property=scale time=0.6 value=100,100 ease=ease\n"
		"layer_add_text text=\"{subtitle}\" name=Line size=52 bold=true color=#ffffff\n"
		"property_set property=position value=960,780\n"
		"key_add property=opacity time=0.6 value=0\n"
		"key_add property=opacity time=1 value=100" },
	{ "blueprint_title", "Blueprint title", "Titles", "White lettering on a drafting grid, tinted blueprint blue.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Paper color=#808080\n"
		"fx_grid\n"
		"fx_cyanotype\n"
		"layer_add_text text=\"{title}\" name=Title size=150 bold=true color=#ffffff\n"
		"property_set property=position value=960,590\n"
		"key_add property=opacity time=0.2 value=0\n"
		"key_add property=opacity time=0.9 value=100\n"
		"layer_add_text text=\"{subtitle}\" name=Note size=40 color=#ffffff\n"
		"property_set property=position value=960,680\n"
		"key_add property=opacity time=0.7 value=0\n"
		"key_add property=opacity time=1.3 value=100" },
	{ "film_grade", "Film grade", "Frames", "An adjustment layer with a teal and orange grade and darkened corners, to drop over footage.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=5\n"
		"layer_add_solid name=Sample color={color}\n"
		"fx_four_color\n"
		"layer_add_adjustment name=Grade\n"
		"fx_teal_orange amount=80\n"
		"fx_vignette" },
	{ "wipe_across", "Wipe across", "Transitions", "A panel wipes in from one side, holds, and wipes on out the other.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.2\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_linear_wipe progress=100 angle=180 feather=0\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.5 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.7 value=0\n"
		"key_add property=fx1.progress time=1.2 value=100 ease=ease\n"
		"key_add property=fx1.angle time=0 value=180 ease=hold\n"
		"key_add property=fx1.angle time=0.6 value=0 ease=hold" },
	{ "wipe_down", "Wipe down", "Transitions", "A panel drops over the frame from the top and carries on out the bottom.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.2\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_linear_wipe progress=100 angle=270 feather=0\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.5 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.7 value=0\n"
		"key_add property=fx1.progress time=1.2 value=100 ease=ease\n"
		"key_add property=fx1.angle time=0 value=270 ease=hold\n"
		"key_add property=fx1.angle time=0.6 value=90 ease=hold" },
	{ "diagonal_wipe", "Diagonal wipe", "Transitions", "A slanted, slightly soft edge crosses the frame corner to corner and back out.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.2\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_linear_wipe progress=100 angle=225 feather=120\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.5 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.7 value=0\n"
		"key_add property=fx1.progress time=1.2 value=100 ease=ease\n"
		"key_add property=fx1.angle time=0 value=225 ease=hold\n"
		"key_add property=fx1.angle time=0.6 value=45 ease=hold" },
	{ "soft_wipe", "Soft wipe", "Transitions", "A wide, feathered edge that washes a color over the frame and off again.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.6\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_linear_wipe progress=100 angle=180 feather=600\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.7 value=0\n"
		"key_add property=fx1.progress time=0.9 value=0\n"
		"key_add property=fx1.progress time=1.6 value=100\n"
		"key_add property=fx1.angle time=0 value=180 ease=hold\n"
		"key_add property=fx1.angle time=0.8 value=0 ease=hold" },
	{ "iris_through", "Iris through", "Transitions", "A circle of color grows from the center to fill the frame, then closes again.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.4\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_iris_wipe progress=100 feather=0\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.6 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.8 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100 ease=ease" },
	{ "iris_corner", "Corner iris", "Transitions", "A circle of color swells out of the top left corner and shrinks back into it.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.4\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_iris_wipe progress=100 center=0,0 feather=0\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.6 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.8 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100 ease=ease" },
	{ "blinds_through", "Blinds through", "Transitions", "Upright strips turn shut over the frame and turn open again.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.4\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_blinds progress=100 width=120 angle=0\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.6 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.8 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100 ease=ease" },
	{ "checker_through", "Checker through", "Transitions", "Squares fill in like a checkerboard until the frame is covered, then clear the same way.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.4\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_checker_wipe progress=100 size=160\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.6 value=0\n"
		"key_add property=fx1.progress time=0.8 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100" },
	{ "pixel_dissolve", "Pixel dissolve", "Transitions", "Small blocks of color pile up over the frame and scatter away.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.4\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_dissolve progress=100 size=12\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.6 value=0\n"
		"key_add property=fx1.progress time=0.8 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100" },
	{ "barn_close", "Barn doors", "Transitions", "Two doors of color close from the sides, meet in the middle, and open again.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.4\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_barn_doors progress=100 feather=0\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.6 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.8 value=0\n"
		"key_add property=fx1.progress time=1.4 value=100 ease=ease" },
	{ "shutter", "Shutter", "Transitions", "Color closes in from the top and bottom like an eyelid and opens again.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_barn_doors progress=100 vertical=1 feather=0\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.4 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.6 value=0\n"
		"key_add property=fx1.progress time=1 value=100 ease=ease" },
	{ "clock_through", "Clock through", "Transitions", "A hand sweeps color around the frame until it is full, then sweeps it away.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.6\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_radial_wipe progress=100\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.7 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.9 value=0\n"
		"key_add property=fx1.progress time=1.6 value=100 ease=ease" },
	{ "push_through", "Push through", "Transitions", "A panel slides in from the left, fills the frame, and slides out to the right.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.2\n"
		"layer_add_solid name=Panel color={color}\n"
		"fx_slide progress=100 angle=180\n"
		"key_add property=fx1.progress time=0 value=100\n"
		"key_add property=fx1.progress time=0.5 value=0 ease=ease\n"
		"key_add property=fx1.progress time=0.7 value=0\n"
		"key_add property=fx1.progress time=1.2 value=100 ease=ease\n"
		"key_add property=fx1.angle time=0 value=180 ease=hold\n"
		"key_add property=fx1.angle time=0.6 value=0 ease=hold" },
	{ "dip_to_color", "Dip to color", "Transitions", "The frame fades to a color and back, the classic way to end one scene and start the next.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.6\n"
		"layer_add_solid name=Panel color={background}\n"
		"key_add property=opacity time=0 value=0\n"
		"key_add property=opacity time=0.7 value=100 ease=ease\n"
		"key_add property=opacity time=0.9 value=100\n"
		"key_add property=opacity time=1.6 value=0 ease=ease" },
	{ "glitch_cut", "Glitch cut", "Transitions", "An adjustment layer that tears the picture apart for a moment, to cover a cut.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=0.8\n"
		"layer_add_solid name=Sample color={color}\n"
		"fx_four_color\n"
		"layer_add_adjustment name=Tear\n"
		"fx_glitch amount=0 bands=18 speed=24\n"
		"key_add property=fx1.amount time=0 value=0\n"
		"key_add property=fx1.amount time=0.4 value=420\n"
		"key_add property=fx1.amount time=0.8 value=0" },
	{ "color_split_cut", "Color split cut", "Transitions", "An adjustment layer that pulls the colors apart and snaps them back, to cover a cut.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=0.8\n"
		"layer_add_solid name=Sample color={color}\n"
		"fx_four_color\n"
		"layer_add_adjustment name=Split\n"
		"fx_rgb_split distance=0\n"
		"key_add property=fx1.distance time=0 value=0\n"
		"key_add property=fx1.distance time=0.4 value=120 ease=ease\n"
		"key_add property=fx1.distance time=0.8 value=0 ease=ease" },
	{ "blur_through", "Blur through", "Transitions", "An adjustment layer that melts the picture into a blur and brings it back sharp.",
		"comp_create name=\"{comp}\" width=1920 height=1080 rate=30 duration=1.2\n"
		"layer_add_solid name=Sample color={color}\n"
		"fx_four_color\n"
		"layer_add_adjustment name=Melt\n"
		"fx_gaussian_blur radius=0\n"
		"key_add property=fx1.radius time=0 value=0\n"
		"key_add property=fx1.radius time=0.6 value=90 ease=ease\n"
		"key_add property=fx1.radius time=1.2 value=0 ease=ease" }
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