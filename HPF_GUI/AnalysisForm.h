// AnalysisForm.h  -  result window for the analysis buttons:
//   compare kernel sizes, compare the 3 versions, scaling, run all images.
// Shows the images (if any), a bar chart of the times and a results table.
#pragma once
#include "Theme.h"

namespace HPFGui {

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;
using namespace System::Collections::Generic;

// Horizontal bar chart drawn by hand (no extra library needed).
public ref class BarChart : public Control
{
public:
	List<String^>^ Labels;
	List<double>^ Values;
	List<Color>^ Colors;
	List<String^>^ ValueTexts;

	BarChart()
	{
		Labels = gcnew List<String^>();
		Values = gcnew List<double>();
		Colors = gcnew List<Color>();
		ValueTexts = gcnew List<String^>();
		this->DoubleBuffered = true;
		this->ResizeRedraw = true;
		this->BackColor = Color::White;
	}

	void Add(String^ label, double value, Color color, String^ valueText)
	{
		Labels->Add(label);
		Values->Add(value);
		Colors->Add(color);
		ValueTexts->Add(valueText);
	}

protected:
	virtual void OnPaint(PaintEventArgs^ e) override
	{
		Graphics^ g = e->Graphics;
		g->Clear(this->BackColor);
		int n = Labels->Count;
		if (n == 0) return;

		double max = 0;
		for (int i = 0; i < n; i++) if (Values[i] > max) max = Values[i];
		if (max <= 0) max = 1;

		System::Drawing::Font^ f = Theme::Regular(9.0f);
		int labelW = Theme::S(170);
		int valueW = Theme::S(170);
		int top = Theme::S(4);
		int avail = this->Height - top - Theme::S(4);
		int rowH = Math::Min(Theme::S(44), Math::Max(Theme::S(16), avail / n));
		int barH = Math::Max(Theme::S(8), rowH * 6 / 10);
		int barMaxW = Math::Max(Theme::S(20), this->Width - labelW - valueW - Theme::S(20));
		TextFormatFlags right = static_cast<TextFormatFlags>(TextFormatFlags::Right | TextFormatFlags::VerticalCenter | TextFormatFlags::EndEllipsis);
		TextFormatFlags left = static_cast<TextFormatFlags>(TextFormatFlags::Left | TextFormatFlags::VerticalCenter);

		SolidBrush^ track = gcnew SolidBrush(Theme::ImageBg());
		for (int i = 0; i < n; i++)
		{
			int y = top + i * rowH;
			System::Drawing::Rectangle labelRect(0, y, labelW, rowH);
			TextRenderer::DrawText(g, Labels[i], f, labelRect, Theme::Text(), right);

			int x0 = labelW + Theme::S(10);
			int by = y + (rowH - barH) / 2;
			g->FillRectangle(track, x0, by, barMaxW, barH);
			int bw = Values[i] > 0 ? (int)(barMaxW * Values[i] / max) : 0;
			if (Values[i] > 0 && bw < 2) bw = 2;
			SolidBrush^ br = gcnew SolidBrush(Colors[i]);
			g->FillRectangle(br, x0, by, bw, barH);
			delete br;

			System::Drawing::Rectangle valueRect(x0 + barMaxW + Theme::S(8), y, valueW, rowH);
			TextRenderer::DrawText(g, ValueTexts[i], f, valueRect, Theme::Muted(), left);
		}
		delete track;
		delete f;
	}
};

// Everything the window shows, filled in by MainForm.
public ref class AnalysisData
{
public:
	String^ Title;
	String^ Subtitle;
	String^ ChartTitle;
	String^ Summary;                        // one line under the table title
	List<Bitmap^>^ Images;                  // image cards (may be empty)
	List<String^>^ ImageCaptions;
	BarChart^ Chart;
	array<String^>^ Columns;
	array<int>^ Widths;
	List<array<String^>^>^ Rows;
	List<int>^ RowStates;                   // 0 neutral, 1 identical (green), 2 differs (red)

	AnalysisData()
	{
		Images = gcnew List<Bitmap^>();
		ImageCaptions = gcnew List<String^>();
		Chart = gcnew BarChart();
		Rows = gcnew List<array<String^>^>();
		RowStates = gcnew List<int>();
		Summary = "";
	}
};

public ref class AnalysisForm : public Form
{
public:
	AnalysisForm(AnalysisData^ d)
	{
		this->Text = d->Title;
		this->BackColor = Theme::Page();
		this->Font = Theme::Regular(9.5f);
		this->StartPosition = FormStartPosition::CenterParent;
		this->ClientSize = System::Drawing::Size(Theme::S(1280), Theme::S(800));
		this->MinimumSize = System::Drawing::Size(Theme::S(800), Theme::S(560));
		this->WindowState = FormWindowState::Maximized;

		// ---- header ----
		Panel^ header = gcnew Panel();
		header->Dock = DockStyle::Top;
		header->Height = Theme::S(64);
		header->BackColor = Theme::Header();
		Label^ title = gcnew Label();
		title->Text = d->Title;
		title->Font = Theme::Semibold(14.0f);
		title->ForeColor = Color::White;
		title->AutoSize = true;
		title->Location = Point(Theme::S(20), Theme::S(8));
		Label^ sub = gcnew Label();
		sub->Text = d->Subtitle;
		sub->Font = Theme::Regular(9.5f);
		sub->ForeColor = Theme::HeaderSub();
		sub->AutoSize = true;
		sub->Location = Point(Theme::S(22), Theme::S(38));
		header->Controls->Add(title);
		header->Controls->Add(sub);

		// ---- body ----
		bool hasImages = d->Images->Count > 0;
		TableLayoutPanel^ body = gcnew TableLayoutPanel();
		body->Dock = DockStyle::Fill;
		body->Padding = System::Windows::Forms::Padding(Theme::S(10));
		body->ColumnCount = 1;
		body->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100.0f));
		body->RowCount = hasImages ? 2 : 1;
		if (hasImages) body->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 55.0f));
		body->RowStyles->Add(gcnew RowStyle(SizeType::Percent, hasImages ? 45.0f : 100.0f));

		if (hasImages)
		{
			int n = d->Images->Count;
			TableLayoutPanel^ cards = gcnew TableLayoutPanel();
			cards->Dock = DockStyle::Fill;
			cards->Margin = System::Windows::Forms::Padding(0);
			cards->ColumnCount = n;
			cards->RowCount = 1;
			cards->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));
			for (int i = 0; i < n; i++)
			{
				cards->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100.0f / n));
				Label^ cap;
				PictureBox^ pic;
				Panel^ card = Theme::MakeImageCard(d->ImageCaptions[i], cap, pic);
				cap->Font = Theme::Semibold(9.5f);
				cap->AutoEllipsis = true;
				pic->Image = d->Images[i];
				cards->Controls->Add(card, i, 0);
			}
			body->Controls->Add(cards, 0, 0);
		}

		TableLayoutPanel^ bottom = gcnew TableLayoutPanel();
		bottom->Dock = DockStyle::Fill;
		bottom->Margin = System::Windows::Forms::Padding(0);
		bottom->ColumnCount = 2;
		bottom->RowCount = 1;
		bottom->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 45.0f));
		bottom->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 55.0f));
		bottom->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));
		bottom->Controls->Add(Theme::MakeCard(d->ChartTitle, d->Chart), 0, 0);

		ListView^ table = gcnew ListView();
		table->View = View::Details;
		table->FullRowSelect = true;
		table->HeaderStyle = ColumnHeaderStyle::Nonclickable;
		table->BorderStyle = BorderStyle::None;
		table->Font = Theme::Regular(9.5f);
		for (int i = 0; i < d->Columns->Length; i++)
			table->Columns->Add(d->Columns[i], Theme::S(d->Widths[i]));
		for (int i = 0; i < d->Rows->Count; i++)
		{
			ListViewItem^ item = gcnew ListViewItem(d->Rows[i]);
			item->UseItemStyleForSubItems = false;
			int last = d->Rows[i]->Length - 1;
			if (d->RowStates[i] == 1) item->SubItems[last]->ForeColor = Theme::Success();
			if (d->RowStates[i] == 2) item->SubItems[last]->ForeColor = Theme::Danger();
			table->Items->Add(item);
		}
		String^ tableTitle = String::IsNullOrEmpty(d->Summary) ? Theme::Str("Results") : String::Format("Results   -   {0}", d->Summary);
		bottom->Controls->Add(Theme::MakeCard(tableTitle, table), 1, 0);
		body->Controls->Add(bottom, 0, hasImages ? 1 : 0);

		this->Controls->Add(body);
		this->Controls->Add(header);
	}
};

}
