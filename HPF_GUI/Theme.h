// Theme.h  -  colours, fonts and small helpers so every window looks the same.
#pragma once

namespace HPFGui {

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

public ref class Theme abstract sealed
{
public:
	static float Scale;   // screen DPI / 96, set once at start-up

	static Theme() { Scale = 1.0f; }

	// Makes a string literal a String^ (needed in "a ? b : c" with literals).
	static String^ Str(String^ s) { return s; }

	// pixels at 100 % -> pixels on this screen
	static int S(int px) { return (int)(px * Scale + 0.5f); }

	static Color Header()   { return Color::FromArgb(15, 23, 42); }    // dark navy
	static Color HeaderSub(){ return Color::FromArgb(148, 163, 184); }
	static Color Page()     { return Color::FromArgb(241, 245, 249); }  // light gray background
	static Color Card()     { return Color::White; }
	static Color Border()   { return Color::FromArgb(226, 232, 240); }
	static Color ImageBg()  { return Color::FromArgb(248, 250, 252); }
	static Color Text()     { return Color::FromArgb(15, 23, 42); }
	static Color Muted()    { return Color::FromArgb(100, 116, 139); }
	static Color Accent()   { return Color::FromArgb(37, 99, 235); }    // blue
	static Color AccentDark(){ return Color::FromArgb(29, 78, 216); }
	static Color AccentSoft(){ return Color::FromArgb(219, 234, 254); }
	static Color Success()  { return Color::FromArgb(22, 163, 74); }
	static Color Danger()   { return Color::FromArgb(220, 38, 38); }
	static Color Warning()  { return Color::FromArgb(217, 119, 6); }

	static System::Drawing::Font^ Regular(float pt) { return gcnew System::Drawing::Font("Segoe UI", pt); }
	static System::Drawing::Font^ Semibold(float pt) { return gcnew System::Drawing::Font("Segoe UI Semibold", pt); }
	static System::Drawing::Font^ Bold(float pt) { return gcnew System::Drawing::Font("Segoe UI", pt, FontStyle::Bold); }
	static System::Drawing::Font^ Mono(float pt) { return gcnew System::Drawing::Font("Consolas", pt); }

	// Filled blue button (primary) or white outlined button (secondary).
	static Button^ MakeButton(String^ text, bool primary)
	{
		Button^ b = gcnew Button();
		b->Text = text;
		b->FlatStyle = FlatStyle::Flat;
		b->Cursor = Cursors::Hand;
		b->UseVisualStyleBackColor = false;
		if (primary)
		{
			b->BackColor = Accent();
			b->ForeColor = Color::White;
			b->Font = Semibold(10.5f);
			b->FlatAppearance->BorderSize = 0;
			b->FlatAppearance->MouseOverBackColor = AccentDark();
			b->FlatAppearance->MouseDownBackColor = AccentDark();
		}
		else
		{
			b->BackColor = Color::White;
			b->ForeColor = Accent();
			b->Font = Semibold(9.5f);
			b->FlatAppearance->BorderSize = 1;
			b->FlatAppearance->BorderColor = Accent();
			b->FlatAppearance->MouseOverBackColor = AccentSoft();
			b->FlatAppearance->MouseDownBackColor = AccentSoft();
		}
		return b;
	}

	// Small gray capital heading in the side panel.
	static Label^ MakeSection(String^ text, int x, int y, int w)
	{
		Label^ l = gcnew Label();
		l->Text = text;
		l->Font = Bold(8.25f);
		l->ForeColor = Muted();
		l->Location = Point(x, y);
		l->Size = System::Drawing::Size(w, S(18));
		return l;
	}

	static Label^ MakeLabel(String^ text, int x, int y, int w, int h)
	{
		Label^ l = gcnew Label();
		l->Text = text;
		l->Font = Regular(9.5f);
		l->ForeColor = Text();
		l->Location = Point(x, y);
		l->Size = System::Drawing::Size(w, h);
		return l;
	}

	// Colour of each version in charts.
	static Color VersionColor(String^ version)
	{
		if (version == "OpenMP") return Accent();
		if (version == "MPI") return Color::FromArgb(124, 58, 237);   // violet
		return Color::FromArgb(71, 85, 105);                            // slate
	}

	// White card with a title line and any control filling the rest.
	static Panel^ MakeCard(String^ title, Control^ content)
	{
		Panel^ card = gcnew Panel();
		card->BackColor = Card();
		card->Dock = DockStyle::Fill;
		card->Margin = Padding(S(6));
		card->Padding = Padding(S(12), S(8), S(12), S(12));
		content->Dock = DockStyle::Fill;
		Label^ caption = gcnew Label();
		caption->Dock = DockStyle::Top;
		caption->Height = S(30);
		caption->Text = title;
		caption->Font = Semibold(10.5f);
		caption->ForeColor = Text();
		caption->TextAlign = ContentAlignment::MiddleLeft;
		card->Controls->Add(content);
		card->Controls->Add(caption);
		return card;
	}

	// White card with a title line and an image filling the rest.
	static Panel^ MakeImageCard(String^ title, Label^% caption, PictureBox^% picture)
	{
		Panel^ card = gcnew Panel();
		card->BackColor = Card();
		card->Dock = DockStyle::Fill;
		card->Margin = Padding(S(6));
		card->Padding = Padding(S(12), S(8), S(12), S(12));

		picture = gcnew PictureBox();
		picture->Dock = DockStyle::Fill;
		picture->SizeMode = PictureBoxSizeMode::Zoom;
		picture->BackColor = ImageBg();

		caption = gcnew Label();
		caption->Dock = DockStyle::Top;
		caption->Height = S(30);
		caption->Text = title;
		caption->Font = Semibold(10.5f);
		caption->ForeColor = Text();
		caption->TextAlign = ContentAlignment::MiddleLeft;

		// the control added last is docked first: caption on top, picture fills the rest
		card->Controls->Add(picture);
		card->Controls->Add(caption);
		return card;
	}
};

}
