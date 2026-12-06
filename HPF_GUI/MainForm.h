// MainForm.h  -  the main window (only the screen part).
// Running the programs and reading their output is in HpfRunner.h.
#pragma once
#include "Theme.h"
#include "HpfRunner.h"
#include "AnalysisForm.h"

namespace HPFGui {

using namespace System;
using namespace System::IO;
using namespace System::Drawing;
using namespace System::Windows::Forms;
using namespace System::ComponentModel;
using namespace System::Diagnostics;
using namespace System::Collections::Generic;

public ref class MainForm : public Form
{
public:
	MainForm()
	{
		imagePaths = gcnew List<String^>();
		seqTimes = gcnew Dictionary<String^, double>();
		seqOutputs = gcnew Dictionary<String^, Bitmap^>();
		runNumber = 0;

		BuildWindow();

		worker = gcnew BackgroundWorker();
		worker->WorkerReportsProgress = true;
		worker->DoWork += gcnew DoWorkEventHandler(this, &MainForm::OnDoWork);
		worker->ProgressChanged += gcnew ProgressChangedEventHandler(this, &MainForm::OnProgress);
		worker->RunWorkerCompleted += gcnew RunWorkerCompletedEventHandler(this, &MainForm::OnCompleted);

		root = Runner::FindRoot(Application::StartupPath);
		if (root == nullptr)
		{
			statusLabel->Text = "Data\\Input folder not found. Keep HPF_GUI inside the solution folder.";
			statusLabel->ForeColor = Theme::Danger();
			runButton->Enabled = false;
			compareButton->Enabled = false;
		}
		else
		{
			rootLabel->Text = root;
			for each (String^ f in Runner::ListImages(Path::Combine(root, "Data", "Input")))
			{
				imagePaths->Add(f);
				imageCombo->Items->Add(Path::GetFileNameWithoutExtension(f));
			}
			int start = imageCombo->Items->IndexOf("test");
			if (imageCombo->Items->Count > 0) imageCombo->SelectedIndex = start >= 0 ? start : 0;
		}
		UpdateVersionUi();
		UpdateKernelUi();
	}

private:
	// ---- state -----------------------------------------------------------
	String^ root;
	List<String^>^ imagePaths;               // full path for each combo entry
	Dictionary<String^, double>^ seqTimes;   // "image|k" -> Sequential time
	Dictionary<String^, Bitmap^>^ seqOutputs;// "image|k" -> Sequential output
	BackgroundWorker^ worker;
	RunJob^ currentJob;
	List<RunResult^>^ jobResults;
	Bitmap^ inputBitmap;
	String^ shownInputPath;
	String^ lastOutputPath;
	int runNumber;

	// ---- controls --------------------------------------------------------
	ComboBox^ imageCombo;
	Label^ imageInfo;
	NumericUpDown^ kernelNum;
	List<Button^>^ presetButtons;
	Label^ kernelInfo;
	RadioButton^ rbSeq;
	RadioButton^ rbOmp;
	RadioButton^ rbMpi;
	NumericUpDown^ threadsNum;
	NumericUpDown^ procsNum;
	NumericUpDown^ repeatsNum;
	Label^ threadsLabel;
	Label^ procsLabel;
	Button^ runButton;
	Button^ compareButton;
	Button^ versionsButton;
	Button^ scalingButton;
	Button^ allButton;
	Label^ inputCaption;
	Label^ outputCaption;
	PictureBox^ inputBox;
	PictureBox^ outputBox;
	Label^ timeLabel;
	Label^ detailLabel;
	Label^ speedLabel;
	Label^ checkLabel;
	TabControl^ tabs;
	ListView^ history;
	TextBox^ logBox;
	ToolStripStatusLabel^ statusLabel;
	ToolStripStatusLabel^ rootLabel;
	ToolStripProgressBar^ progress;

	// ======================================================================
	// Building the window
	// ======================================================================
	void BuildWindow()
	{
		this->SuspendLayout();
		this->Text = L"Parallel High Pass Filter \u2013 HPC Project 2";
		this->Font = Theme::Regular(9.5f);
		this->BackColor = Theme::Page();
		this->StartPosition = FormStartPosition::CenterScreen;
		this->ClientSize = System::Drawing::Size(Theme::S(1280), Theme::S(800));
		this->MinimumSize = System::Drawing::Size(Theme::S(900), Theme::S(600));
		this->WindowState = FormWindowState::Maximized;

		Control^ center = BuildCenter();
		Control^ sidebar = BuildSidebar();
		Control^ status = BuildStatusBar();
		Control^ header = BuildHeader();
		// the control added last is docked first:
		// header (top), status bar (bottom), side panel (left), centre fills the rest
		this->Controls->Add(center);
		this->Controls->Add(sidebar);
		this->Controls->Add(status);
		this->Controls->Add(header);
		this->ResumeLayout(false);
		this->PerformLayout();
	}

	Control^ BuildHeader()
	{
		Panel^ header = gcnew Panel();
		header->Dock = DockStyle::Top;
		header->Height = Theme::S(72);
		header->BackColor = Theme::Header();

		Panel^ accentBar = gcnew Panel();
		accentBar->BackColor = Theme::Accent();
		accentBar->Location = Point(Theme::S(20), Theme::S(16));
		accentBar->Size = System::Drawing::Size(Theme::S(5), Theme::S(40));

		Label^ title = gcnew Label();
		title->Text = "Parallel High Pass Filter";
		title->Font = Theme::Semibold(16.0f);
		title->ForeColor = Color::White;
		title->AutoSize = true;
		title->Location = Point(Theme::S(34), Theme::S(9));

		Label^ sub = gcnew Label();
		sub->Text = L"HPC Project 2   \u00B7   Sequential   \u00B7   OpenMP   \u00B7   MPI   \u00B7   dynamic kernel size (bonus)";
		sub->Font = Theme::Regular(9.5f);
		sub->ForeColor = Theme::HeaderSub();
		sub->AutoSize = true;
		sub->Location = Point(Theme::S(36), Theme::S(44));

		header->Controls->Add(accentBar);
		header->Controls->Add(title);
		header->Controls->Add(sub);
		return header;
	}

	Control^ BuildStatusBar()
	{
		StatusStrip^ strip = gcnew StatusStrip();
		strip->BackColor = Color::White;
		strip->SizingGrip = false;
		statusLabel = gcnew ToolStripStatusLabel("Ready");
		statusLabel->Spring = true;
		statusLabel->TextAlign = ContentAlignment::MiddleLeft;
		progress = gcnew ToolStripProgressBar();
		progress->Style = ProgressBarStyle::Marquee;
		progress->Visible = false;
		progress->Size = System::Drawing::Size(Theme::S(160), Theme::S(16));
		rootLabel = gcnew ToolStripStatusLabel("");
		rootLabel->ForeColor = Theme::Muted();
		strip->Items->Add(statusLabel);
		strip->Items->Add(progress);
		strip->Items->Add(rootLabel);
		return strip;
	}

	NumericUpDown^ MakeNumber(int x, int y, int min, int max, int value)
	{
		NumericUpDown^ n = gcnew NumericUpDown();
		n->Location = Point(x, y);
		n->Width = Theme::S(90);
		n->Minimum = Decimal(min);
		n->Maximum = Decimal(max);
		n->Value = Decimal(value);
		n->TextAlign = HorizontalAlignment::Center;
		n->Font = Theme::Semibold(10.0f);
		return n;
	}

	RadioButton^ MakeSegment(String^ text, int x, int y)
	{
		RadioButton^ rb = gcnew RadioButton();
		rb->Text = text;
		rb->Appearance = Appearance::Button;
		rb->FlatStyle = FlatStyle::Flat;
		rb->TextAlign = ContentAlignment::MiddleCenter;
		rb->Font = Theme::Semibold(9.5f);
		rb->Location = Point(x, y);
		rb->Size = System::Drawing::Size(Theme::S(91), Theme::S(36));
		rb->Cursor = Cursors::Hand;
		rb->BackColor = Color::White;
		rb->FlatAppearance->BorderColor = Theme::Border();
		rb->FlatAppearance->CheckedBackColor = Theme::Accent();
		rb->FlatAppearance->MouseOverBackColor = Theme::AccentSoft();
		rb->CheckedChanged += gcnew EventHandler(this, &MainForm::OnVersionChanged);
		return rb;
	}

	Button^ MakeActionButton(String^ text, int x, int y, int w, RunMode mode)
	{
		Button^ b = Theme::MakeButton(text, false);
		b->Location = Point(x, y);
		b->Size = System::Drawing::Size(w, Theme::S(36));
		b->Tag = (int)mode;
		b->Click += gcnew EventHandler(this, &MainForm::OnAction);
		return b;
	}

	LinkLabel^ MakeLink(String^ text, int x, int y)
	{
		LinkLabel^ l = gcnew LinkLabel();
		l->Text = text;
		l->Location = Point(x, y);
		l->AutoSize = true;
		l->LinkColor = Theme::Accent();
		l->ActiveLinkColor = Theme::AccentDark();
		l->LinkBehavior = LinkBehavior::HoverUnderline;
		return l;
	}

	Control^ BuildSidebar()
	{
		Panel^ side = gcnew Panel();
		side->Dock = DockStyle::Left;
		side->Width = Theme::S(330);
		side->BackColor = Color::White;
		side->AutoScroll = true;

		Panel^ line = gcnew Panel();
		line->Dock = DockStyle::Right;
		line->Width = 1;
		line->BackColor = Theme::Border();
		side->Controls->Add(line);

		int x = Theme::S(22);
		int w = Theme::S(280);
		int y = Theme::S(18);

		// ---- image ----
		side->Controls->Add(Theme::MakeSection("INPUT IMAGE", x, y, w));
		y += Theme::S(24);
		imageCombo = gcnew ComboBox();
		imageCombo->DropDownStyle = ComboBoxStyle::DropDownList;
		imageCombo->Location = Point(x, y);
		imageCombo->Width = Theme::S(186);
		imageCombo->Font = Theme::Regular(10.0f);
		imageCombo->MaxDropDownItems = 24;
		imageCombo->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::OnImageChanged);
		side->Controls->Add(imageCombo);
		Button^ browse = Theme::MakeButton(L"Browse\u2026", false);
		browse->Location = Point(x + Theme::S(194), y - 1);
		browse->Size = System::Drawing::Size(Theme::S(86), imageCombo->Height + 2);
		browse->Click += gcnew EventHandler(this, &MainForm::OnBrowse);
		side->Controls->Add(browse);
		y += Theme::S(36);
		imageInfo = Theme::MakeLabel("", x, y, w, Theme::S(36));
		imageInfo->ForeColor = Theme::Muted();
		imageInfo->Font = Theme::Regular(8.75f);
		side->Controls->Add(imageInfo);
		y += Theme::S(46);

		// ---- kernel ----
		side->Controls->Add(Theme::MakeSection("KERNEL SIZE k  (BONUS: ANY ODD k)", x, y, w));
		y += Theme::S(24);
		kernelNum = MakeNumber(x, y + Theme::S(2), 3, 31, 3);
		kernelNum->Width = Theme::S(70);
		kernelNum->Increment = Decimal(2);
		kernelNum->ValueChanged += gcnew EventHandler(this, &MainForm::OnKernelChanged);
		side->Controls->Add(kernelNum);
		presetButtons = gcnew List<Button^>();
		array<int>^ presets = { 3, 5, 7, 9 };
		for (int i = 0; i < presets->Length; i++)
		{
			Button^ b = Theme::MakeButton(presets[i].ToString(), false);
			b->Location = Point(x + Theme::S(82) + i * Theme::S(50), y);
			b->Size = System::Drawing::Size(Theme::S(44), Theme::S(32));
			b->Tag = presets[i];
			b->Click += gcnew EventHandler(this, &MainForm::OnPreset);
			presetButtons->Add(b);
			side->Controls->Add(b);
		}
		y += Theme::S(40);
		kernelInfo = Theme::MakeLabel("", x, y, w, Theme::S(56));
		kernelInfo->ForeColor = Theme::Muted();
		kernelInfo->Font = Theme::Regular(8.75f);
		side->Controls->Add(kernelInfo);
		y += Theme::S(62);

		// ---- version ----
		side->Controls->Add(Theme::MakeSection("VERSION", x, y, w));
		y += Theme::S(24);
		rbSeq = MakeSegment("Sequential", x, y);
		rbOmp = MakeSegment("OpenMP", x + Theme::S(94), y);
		rbMpi = MakeSegment("MPI", x + Theme::S(188), y);
		side->Controls->Add(rbSeq);
		side->Controls->Add(rbOmp);
		side->Controls->Add(rbMpi);
		y += Theme::S(48);

		threadsLabel = Theme::MakeLabel("OpenMP threads", x, y + Theme::S(4), Theme::S(170), Theme::S(22));
		threadsNum = MakeNumber(x + Theme::S(190), y, 1, 64, Math::Min(Environment::ProcessorCount, 64));
		side->Controls->Add(threadsLabel);
		side->Controls->Add(threadsNum);
		y += Theme::S(36);
		procsLabel = Theme::MakeLabel("MPI processes", x, y + Theme::S(4), Theme::S(170), Theme::S(22));
		procsNum = MakeNumber(x + Theme::S(190), y, 1, 64, 4);
		side->Controls->Add(procsLabel);
		side->Controls->Add(procsNum);
		y += Theme::S(36);
		Label^ repLabel = Theme::MakeLabel("Repeats (time = average)", x, y + Theme::S(4), Theme::S(180), Theme::S(22));
		repeatsNum = MakeNumber(x + Theme::S(190), y, 1, 1000, 10);
		side->Controls->Add(repLabel);
		side->Controls->Add(repeatsNum);
		y += Theme::S(48);

		// ---- actions ----
		runButton = Theme::MakeButton(L"\u25B6   Run filter", true);
		runButton->Location = Point(x, y);
		runButton->Size = System::Drawing::Size(w, Theme::S(46));
		runButton->Tag = (int)RunMode::Single;
		runButton->Click += gcnew EventHandler(this, &MainForm::OnAction);
		side->Controls->Add(runButton);
		y += Theme::S(54);
		side->Controls->Add(Theme::MakeSection("ANALYSIS", x, y, w));
		y += Theme::S(24);
		compareButton = MakeActionButton("Compare kernel sizes   (k = 3, 5, 7, 9)", x, y, w, RunMode::Kernels);
		side->Controls->Add(compareButton);
		y += Theme::S(42);
		versionsButton = MakeActionButton("Compare the 3 versions", x, y, w, RunMode::Versions);
		side->Controls->Add(versionsButton);
		y += Theme::S(42);
		scalingButton = MakeActionButton("Scaling: 1, 2, 4, 8 threads / processes", x, y, w, RunMode::Scaling);
		side->Controls->Add(scalingButton);
		y += Theme::S(42);
		allButton = MakeActionButton("Run all images   (selected version)", x, y, w, RunMode::AllImages);
		side->Controls->Add(allButton);
		y += Theme::S(48);

		LinkLabel^ openFolder = MakeLink("Open Data\\Output folder", x, y);
		openFolder->LinkClicked += gcnew LinkLabelLinkClickedEventHandler(this, &MainForm::OnOpenFolder);
		side->Controls->Add(openFolder);
		LinkLabel^ saveCsv = MakeLink("Save run history (CSV)", x + Theme::S(150), y);
		saveCsv->LinkClicked += gcnew LinkLabelLinkClickedEventHandler(this, &MainForm::OnSaveCsv);
		side->Controls->Add(saveCsv);
		y += Theme::S(30);

		Label^ tip = Theme::MakeLabel(
			"Every run starts the real HPF_Sequential / HPF_OpenMP / HPF_MPI programs, "
			"so the times are the same as on the command line. Each output is checked "
			"against the expected k = 3 result or the Sequential output. "
			"Double-click an image to open it full size.", x, y, w, Theme::S(76));
		tip->ForeColor = Theme::Muted();
		tip->Font = Theme::Regular(8.5f);
		side->Controls->Add(tip);
		y += Theme::S(84);

		// empty label at the bottom so scrolling leaves a margin
		Label^ spacer = Theme::MakeLabel("", x, y, 1, Theme::S(8));
		side->Controls->Add(spacer);

		rbSeq->Checked = true;
		return side;
	}

	Control^ BuildCenter()
	{
		TableLayoutPanel^ layout = gcnew TableLayoutPanel();
		layout->Dock = DockStyle::Fill;
		layout->Padding = System::Windows::Forms::Padding(Theme::S(10));
		layout->ColumnCount = 1;
		layout->RowCount = 2;
		layout->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 100.0f));
		layout->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));
		layout->RowStyles->Add(gcnew RowStyle(SizeType::Absolute, (float)Theme::S(250)));

		// ---- images side by side ----
		TableLayoutPanel^ images = gcnew TableLayoutPanel();
		images->Dock = DockStyle::Fill;
		images->Margin = System::Windows::Forms::Padding(0);
		images->ColumnCount = 2;
		images->RowCount = 1;
		images->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 50.0f));
		images->ColumnStyles->Add(gcnew ColumnStyle(SizeType::Percent, 50.0f));
		images->RowStyles->Add(gcnew RowStyle(SizeType::Percent, 100.0f));
		images->Controls->Add(Theme::MakeImageCard("Input", inputCaption, inputBox), 0, 0);
		images->Controls->Add(Theme::MakeImageCard(L"Output  \u2013  press Run", outputCaption, outputBox), 1, 0);
		inputBox->DoubleClick += gcnew EventHandler(this, &MainForm::OnOpenInput);
		outputBox->DoubleClick += gcnew EventHandler(this, &MainForm::OnOpenOutput);
		inputBox->Cursor = Cursors::Hand;
		outputBox->Cursor = Cursors::Hand;
		layout->Controls->Add(images, 0, 0);

		// ---- bottom: result card + tabs ----
		Panel^ bottom = gcnew Panel();
		bottom->Dock = DockStyle::Fill;
		bottom->Margin = System::Windows::Forms::Padding(Theme::S(6), 0, Theme::S(6), 0);

		Panel^ result = gcnew Panel();
		result->Dock = DockStyle::Top;
		result->Height = Theme::S(86);
		result->BackColor = Color::White;

		Panel^ resultAccent = gcnew Panel();
		resultAccent->Dock = DockStyle::Left;
		resultAccent->Width = Theme::S(5);
		resultAccent->BackColor = Theme::Accent();
		result->Controls->Add(resultAccent);

		Label^ timeTitle = Theme::MakeLabel("FILTER TIME", Theme::S(22), Theme::S(8), Theme::S(200), Theme::S(18));
		timeTitle->Font = Theme::Bold(8.25f);
		timeTitle->ForeColor = Theme::Muted();
		result->Controls->Add(timeTitle);

		timeLabel = gcnew Label();
		timeLabel->Text = "-- ms";
		timeLabel->Font = Theme::Semibold(20.0f);
		timeLabel->ForeColor = Theme::Muted();
		timeLabel->AutoSize = true;
		timeLabel->Location = Point(Theme::S(18), Theme::S(24));
		result->Controls->Add(timeLabel);

		speedLabel = gcnew Label();
		speedLabel->Text = "";
		speedLabel->Font = Theme::Semibold(12.0f);
		speedLabel->ForeColor = Theme::Accent();
		speedLabel->AutoSize = true;
		speedLabel->Location = Point(Theme::S(250), Theme::S(10));
		result->Controls->Add(speedLabel);

		checkLabel = gcnew Label();
		checkLabel->Text = "";
		checkLabel->Font = Theme::Semibold(9.5f);
		checkLabel->AutoSize = true;
		checkLabel->Location = Point(Theme::S(252), Theme::S(38));
		result->Controls->Add(checkLabel);

		detailLabel = gcnew Label();
		detailLabel->Text = "Choose an image, a kernel size and a version, then press Run.";
		detailLabel->Font = Theme::Regular(9.0f);
		detailLabel->ForeColor = Theme::Muted();
		detailLabel->AutoSize = true;
		detailLabel->Location = Point(Theme::S(252), Theme::S(60));
		result->Controls->Add(detailLabel);

		Panel^ gap = gcnew Panel();
		gap->Dock = DockStyle::Top;
		gap->Height = Theme::S(8);

		tabs = gcnew TabControl();
		tabs->Dock = DockStyle::Fill;
		tabs->Font = Theme::Regular(9.5f);
		TabPage^ histPage = gcnew TabPage("Run history");
		TabPage^ logPage = gcnew TabPage("Program output");
		histPage->BackColor = Color::White;

		history = gcnew ListView();
		history->Dock = DockStyle::Fill;
		history->View = View::Details;
		history->FullRowSelect = true;
		history->HeaderStyle = ColumnHeaderStyle::Nonclickable;
		history->BorderStyle = BorderStyle::None;
		history->Font = Theme::Regular(9.5f);
		array<String^>^ cols = { "#", "Version", "Threads / procs", "Image", "Size", "Kernel", "Time (ms)", "Speedup", "Check" };
		array<int>^ widths = { 40, 95, 120, 130, 95, 70, 100, 85, 330 };
		for (int i = 0; i < cols->Length; i++)
			history->Columns->Add(cols[i], Theme::S(widths[i]));
		histPage->Controls->Add(history);

		logBox = gcnew TextBox();
		logBox->Dock = DockStyle::Fill;
		logBox->Multiline = true;
		logBox->ReadOnly = true;
		logBox->ScrollBars = ScrollBars::Vertical;
		logBox->Font = Theme::Mono(9.5f);
		logBox->BackColor = Color::FromArgb(15, 23, 42);
		logBox->ForeColor = Color::FromArgb(226, 232, 240);
		logBox->BorderStyle = BorderStyle::None;
		logPage->Controls->Add(logBox);

		tabs->TabPages->Add(histPage);
		tabs->TabPages->Add(logPage);

		// added last = docked first: result card on top, gap, tabs fill the rest
		bottom->Controls->Add(tabs);
		bottom->Controls->Add(gap);
		bottom->Controls->Add(result);
		layout->Controls->Add(bottom, 0, 1);
		return layout;
	}

	// ======================================================================
	// Small helpers
	// ======================================================================
	String^ CurrentVersion()
	{
		if (rbOmp->Checked) return "OpenMP";
		if (rbMpi->Checked) return "MPI";
		return "Sequential";
	}

	String^ Key(RunStep^ s)
	{
		return String::Format("{0}|{1}", s->ImagePath->ToLowerInvariant(), s->K);
	}

	static String^ Ms(double v)
	{
		return v.ToString("0.000", System::Globalization::CultureInfo::InvariantCulture);
	}

	void OpenFile(String^ path)
	{
		if (String::IsNullOrEmpty(path) || !File::Exists(path)) return;
		ProcessStartInfo^ psi = gcnew ProcessStartInfo(path);
		psi->UseShellExecute = true;
		try { Process::Start(psi); }
		catch (Exception^) {}
	}

	void SetBusy(bool busy, String^ text)
	{
		array<Button^>^ buttons = { runButton, compareButton, versionsButton, scalingButton, allButton };
		for each (Button^ b in buttons) b->Enabled = !busy;
		imageCombo->Enabled = !busy;
		runButton->Text = busy ? Theme::Str(L"Running\u2026") : Theme::Str(L"\u25B6   Run filter");
		runButton->BackColor = busy ? Theme::Muted() : Theme::Accent();
		progress->Visible = busy;
		statusLabel->Text = text;
		statusLabel->ForeColor = Theme::Text();
		this->Cursor = busy ? Cursors::AppStarting : Cursors::Default;
	}

	void UpdateVersionUi()
	{
		array<RadioButton^>^ all = { rbSeq, rbOmp, rbMpi };
		for each (RadioButton^ rb in all)
		{
			rb->ForeColor = rb->Checked ? Color::White : Theme::Text();
			rb->FlatAppearance->BorderColor = rb->Checked ? Theme::Accent() : Theme::Border();
		}
		threadsNum->Enabled = rbOmp->Checked;
		threadsLabel->ForeColor = rbOmp->Checked ? Theme::Text() : Theme::Muted();
		procsNum->Enabled = rbMpi->Checked;
		procsLabel->ForeColor = rbMpi->Checked ? Theme::Text() : Theme::Muted();

		if (root != nullptr && !worker->IsBusy)
		{
			String^ project = String::Concat("HPF_", CurrentVersion());
			String^ exe = Runner::FindExe(root, project);
			if (exe == nullptr)
			{
				statusLabel->Text = String::Format("{0}.exe is not built yet: choose Release / x64 and Build > Build Solution.", project);
				statusLabel->ForeColor = Theme::Warning();
			}
			else
			{
				statusLabel->Text = String::Format("Ready  -  {0}", exe->Substring(root->Length)->TrimStart('\\'));
				statusLabel->ForeColor = Theme::Text();
			}
		}
	}

	void UpdateKernelUi()
	{
		int k = Decimal::ToInt32(kernelNum->Value);
		if (k == 3)
			kernelInfo->Text = "k = 3 is the project kernel:\r\n0 -1 0  /  -1 4 -1  /  0 -1 0";
		else
			kernelInfo->Text = String::Format(
				L"{0} \u00D7 {0} bonus kernel: every weight is -1, the centre is {1}. "
				L"The result is scaled by 4/{1} so the brightness stays like k = 3.", k, k * k - 1);
		for each (Button^ b in presetButtons)
		{
			bool on = safe_cast<int>(b->Tag) == k;
			b->BackColor = on ? Theme::Accent() : Color::White;
			b->ForeColor = on ? Color::White : Theme::Accent();
		}
	}

	void ShowInput(String^ path)
	{
		if (String::Equals(path, shownInputPath, StringComparison::OrdinalIgnoreCase)) return;
		try { inputBitmap = Runner::LoadBitmap(path); }
		catch (Exception^ ex)
		{
			MessageBox::Show(this, String::Format("Could not open the image:\n{0}", ex->Message), "Image",
				MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}
		shownInputPath = path;
		inputBox->Image = inputBitmap;
		String^ name = Path::GetFileNameWithoutExtension(path);
		inputCaption->Text = String::Format(L"Input  \u2013  {0}  ({1} \u00D7 {2})", name, inputBitmap->Width, inputBitmap->Height);
		String^ shown = (root != nullptr && path->StartsWith(root, StringComparison::OrdinalIgnoreCase))
			? path->Substring(root->Length)->TrimStart('\\') : path;
		imageInfo->Text = String::Format(L"{0} \u00D7 {1} pixels\r\n{2}", inputBitmap->Width, inputBitmap->Height, shown);
	}

	void AddHistory(RunJob^ job, RunResult^ r)
	{
		runNumber++;
		RunStep^ s = r->Step;
		String^ size = r->Output != nullptr ? String::Format("{0} x {1}", r->Output->Width, r->Output->Height) : Theme::Str("-");
		array<String^>^ cells = {
			runNumber.ToString(), s->Version, s->WorkersText(), s->ImageName(), size,
			String::Format("{0} x {0}", s->K),
			r->Ok ? Ms(r->TimeMs) : Theme::Str("failed"),
			SpeedText(r),
			r->Ok ? r->CheckText : r->Error };
		ListViewItem^ item = gcnew ListViewItem(cells);
		item->UseItemStyleForSubItems = false;
		Color c = Theme::Muted();
		if (!r->Ok || r->CheckState == 2) c = Theme::Danger();
		else if (r->CheckState == 1) c = Theme::Success();
		item->SubItems[8]->ForeColor = c;
		history->Items->Insert(0, item);
	}

	// Speedup and correctness check for one result (window thread).
	void Evaluate(RunResult^ r)
	{
		RunStep^ s = r->Step;
		String^ key = Key(s);
		double seqTime = 0;
		if (s->Version == "Sequential")
		{
			seqTimes[key] = r->TimeMs;
			r->Speedup = 1.0;
		}
		else if (seqTimes->TryGetValue(key, seqTime) && r->TimeMs > 0)
			r->Speedup = seqTime / r->TimeMs;

		String^ expected = Path::Combine(root, "Data", "Output", "expected");
		expected = Path::Combine(expected, String::Format("{0}_k3.png", s->ImageName()));
		bool isDataInput = s->ImagePath->StartsWith(Path::Combine(root, "Data", "Input"), StringComparison::OrdinalIgnoreCase);
		Bitmap^ seqOut = nullptr;
		if (s->K == 3 && isDataInput && File::Exists(expected))
		{
			Bitmap^ refBmp = Runner::LoadBitmap(expected);
			long long d = Runner::CountDiff(r->Output, refBmp);
			delete refBmp;
			if (d == 0) { r->CheckState = 1; r->CheckText = "MATCH: identical to the expected k = 3 result"; }
			else if (d < 0) { r->CheckState = 2; r->CheckText = "MISMATCH: size differs from the expected result"; }
			else { r->CheckState = 2; r->CheckText = String::Format("MISMATCH: {0} pixels differ from the expected k = 3 result", d); }
		}
		else if (s->Version != "Sequential" && seqOutputs->TryGetValue(key, seqOut))
		{
			long long d = Runner::CountDiff(r->Output, seqOut);
			if (d == 0) { r->CheckState = 1; r->CheckText = String::Format("MATCH: identical to the Sequential output (k = {0})", s->K); }
			else { r->CheckState = 2; r->CheckText = String::Format("MISMATCH: {0} pixels differ from the Sequential output", d); }
		}
		else if (s->Version == "Sequential")
			r->CheckText = String::Format("Reference for OpenMP / MPI (k = {0})", s->K);
		else
			r->CheckText = String::Format("No reference yet: run Sequential with k = {0} to compare", s->K);

		if (s->Version == "Sequential") seqOutputs[key] = r->Output;
	}

	// ======================================================================
	// Showing one result (window thread)
	// ======================================================================
	void ShowResult(RunJob^ job, RunResult^ r)
	{
		RunStep^ s = r->Step;
		logBox->AppendText(r->Log);
		logBox->AppendText("\r\n");
		ShowInput(s->ImagePath);

		if (!r->Ok)
		{
			timeLabel->Text = "Failed";
			timeLabel->ForeColor = Theme::Danger();
			speedLabel->Text = "";
			checkLabel->Text = r->Error;
			checkLabel->ForeColor = Theme::Danger();
			detailLabel->Text = String::Format(L"{0}  \u00B7  {1}  \u00B7  k = {2}", s->Version, s->WorkersText(), s->K);
			AddHistory(job, r);
			tabs->SelectedIndex = 1;
			return;
		}

		Evaluate(r);

		lastOutputPath = r->OutputPath;
		outputBox->Image = r->Output;
		outputCaption->Text = String::Format(L"Output  \u2013  {0}, {1}, k = {2}", s->Version, s->WorkersText(), s->K);

		timeLabel->Text = String::Format("{0} ms", Ms(r->TimeMs));
		timeLabel->ForeColor = Theme::Text();
		String^ detail = String::Format(L"{0}  \u00B7  {1}  \u00B7  {2}  ({3} \u00D7 {4})  \u00B7  kernel {5} \u00D7 {5}  \u00B7  average of {6} runs",
			s->Version, s->WorkersText(), s->ImageName(), r->Output->Width, r->Output->Height, s->K, job->Repeats);
		if (s->Version == "MPI" && r->ComputeMs >= 0)
			detail = String::Concat(detail, String::Format(L"  \u00B7  computation {0} ms, communication {1} ms",
				Ms(r->ComputeMs), Ms(Math::Max(0.0, r->TimeMs - r->ComputeMs))));
		detailLabel->Text = detail;

		if (s->Version == "Sequential")
		{
			speedLabel->Text = "Sequential baseline";
			speedLabel->ForeColor = Theme::Accent();
		}
		else if (r->Speedup > 0)
		{
			speedLabel->Text = String::Format(L"Speedup vs Sequential: {0}\u00D7",
				r->Speedup.ToString("0.00", System::Globalization::CultureInfo::InvariantCulture));
			speedLabel->ForeColor = Theme::Accent();
		}
		else
		{
			speedLabel->Text = "Speedup: run Sequential with the same image and k first";
			speedLabel->ForeColor = Theme::Muted();
		}

		checkLabel->Text = r->CheckText;
		checkLabel->ForeColor = r->CheckState == 1 ? Theme::Success() : (r->CheckState == 2 ? Theme::Danger() : Theme::Muted());
		AddHistory(job, r);
	}

	// ======================================================================
	// The analysis window after a multi-run button
	// ======================================================================
	void AddTableRow(AnalysisData^ d, array<String^>^ row, RunResult^ r)
	{
		d->Rows->Add(row);
		d->RowStates->Add(r->Ok ? r->CheckState : 2);
	}

	String^ SpeedText(RunResult^ r)
	{
		if (r->Speedup <= 0) return "-";
		return String::Concat(r->Speedup.ToString("0.00", System::Globalization::CultureInfo::InvariantCulture), "x");
	}

	void ShowAnalysis(RunJob^ job, List<RunResult^>^ results)
	{
		if (results->Count == 0) return;
		RunStep^ first = results[0]->Step;
		AnalysisData^ d = gcnew AnalysisData();
		String^ img = first->ImageName();
		String^ avg = String::Format("average of {0} runs per measurement", job->Repeats);
		int matches = 0, mismatches = 0;
		for each (RunResult^ r in results)
		{
			if (r->CheckState == 1) matches++;
			if (!r->Ok || r->CheckState == 2) mismatches++;
		}

		if (job->Mode == RunMode::Kernels)
		{
			d->Title = String::Format("Kernel size comparison  -  {0}", img);
			d->Subtitle = String::Format(L"{0} ({1})   \u00B7   {2}   \u00B7   bigger k = wider neighbourhood, thicker edges, more work per pixel",
				first->Version, first->WorkersText(), avg);
			d->ChartTitle = "Filter time per kernel size";
			d->Images->Add(inputBitmap);
			d->ImageCaptions->Add(String::Format("Input  ({0} x {1})", inputBitmap->Width, inputBitmap->Height));
			double t3 = -1;
			for each (RunResult^ r in results) if (r->Ok && r->Step->K == 3) t3 = r->TimeMs;
			d->Columns = gcnew array<String^>{ "Kernel", "Time (ms)", "vs k = 3", "Check" };
			d->Widths = gcnew array<int>{ 90, 100, 90, 380 };
			array<Color>^ shades = { Color::FromArgb(147, 197, 253), Color::FromArgb(96, 165, 250), Theme::Accent(), Theme::AccentDark(), Color::FromArgb(30, 64, 175) };
			int i = 0;
			for each (RunResult^ r in results)
			{
				int k = r->Step->K;
				String^ ratio = (t3 > 0 && r->Ok) ? String::Format("{0}x", (r->TimeMs / t3).ToString("0.0", System::Globalization::CultureInfo::InvariantCulture)) : Theme::Str("-");
				if (r->Ok)
				{
					d->Images->Add(r->Output);
					d->ImageCaptions->Add(String::Format("k = {0}   -   {1} ms", k, Ms(r->TimeMs)));
				}
				d->Chart->Add(String::Format("k = {0} x {0}", k), r->Ok ? r->TimeMs : 0, shades[Math::Min(i, 4)],
					r->Ok ? String::Format("{0} ms   ({1})", Ms(r->TimeMs), ratio) : Theme::Str("failed"));
				AddTableRow(d, gcnew array<String^>{ String::Format("{0} x {0}", k), r->Ok ? Ms(r->TimeMs) : Theme::Str("failed"), ratio, r->Ok ? r->CheckText : r->Error }, r);
				i++;
			}
		}
		else if (job->Mode == RunMode::Versions || job->Mode == RunMode::Scaling)
		{
			bool versions = job->Mode == RunMode::Versions;
			d->Title = versions ? String::Format("Sequential vs OpenMP vs MPI  -  {0}", img)
			                    : String::Format("Scaling with threads / processes  -  {0}", img);
			d->Subtitle = String::Format(L"{0} ({1} x {2})   \u00B7   kernel {3} x {3}   \u00B7   {4}   \u00B7   speedup = T(sequential) / T(parallel), efficiency = speedup / workers",
				img, inputBitmap->Width, inputBitmap->Height, first->K, avg);
			d->ChartTitle = "Filter time (shorter is faster)";
			if (versions)
			{
				d->Images->Add(inputBitmap);
				d->ImageCaptions->Add(String::Format("Input  ({0} x {1})", inputBitmap->Width, inputBitmap->Height));
			}
			d->Columns = gcnew array<String^>{ "Version", "Workers", "Time (ms)", "Speedup", "Efficiency", "Check" };
			d->Widths = gcnew array<int>{ 95, 105, 90, 80, 85, 360 };
			for each (RunResult^ r in results)
			{
				RunStep^ s = r->Step;
				String^ eff = r->Speedup > 0
					? String::Format("{0} %", (100.0 * r->Speedup / s->Workers()).ToString("0", System::Globalization::CultureInfo::InvariantCulture)) : Theme::Str("-");
				if (versions && r->Ok)
				{
					d->Images->Add(r->Output);
					d->ImageCaptions->Add(String::Format("{0} ({1})  -  {2} ms  -  {3}", s->Version, s->WorkersText(), Ms(r->TimeMs), SpeedText(r)));
				}
				String^ label = s->Version == "Sequential" ? Theme::Str("Sequential") : String::Format("{0}, {1}", s->Version, s->WorkersText());
				d->Chart->Add(label, r->Ok ? r->TimeMs : 0, Theme::VersionColor(s->Version),
					r->Ok ? String::Format("{0} ms   ({1})", Ms(r->TimeMs), SpeedText(r)) : Theme::Str("failed"));
				AddTableRow(d, gcnew array<String^>{ s->Version, s->WorkersText(), r->Ok ? Ms(r->TimeMs) : Theme::Str("failed"),
					SpeedText(r), eff, r->Ok ? r->CheckText : r->Error }, r);
			}
		}
		else   // AllImages
		{
			d->Title = String::Format("All images  -  {0} ({1})", first->Version, first->WorkersText());
			d->Subtitle = String::Format(L"{0} images from Data\\Input   \u00B7   kernel {1} x {1}   \u00B7   {2}   \u00B7   outputs saved in Data\\Output",
				results->Count, first->K, avg);
			d->ChartTitle = "Filter time per image";
			d->Columns = gcnew array<String^>{ "Image", "Size", "Time (ms)", "Speedup", "Check" };
			d->Widths = gcnew array<int>{ 120, 95, 90, 75, 380 };
			double total = 0;
			for each (RunResult^ r in results)
			{
				RunStep^ s = r->Step;
				String^ size = r->Output != nullptr ? String::Format("{0} x {1}", r->Output->Width, r->Output->Height) : Theme::Str("-");
				if (r->Ok) total += r->TimeMs;
				d->Chart->Add(String::Format("{0}  ({1})", s->ImageName(), size), r->Ok ? r->TimeMs : 0,
					Theme::VersionColor(s->Version), r->Ok ? String::Format("{0} ms", Ms(r->TimeMs)) : Theme::Str("failed"));
				AddTableRow(d, gcnew array<String^>{ s->ImageName(), size, r->Ok ? Ms(r->TimeMs) : Theme::Str("failed"),
					SpeedText(r), r->Ok ? r->CheckText : r->Error }, r);
			}
			d->Subtitle = String::Concat(d->Subtitle, String::Format(L"   \u00B7   total {0} ms", Ms(total)));
		}

		d->Summary = String::Format("{0} of {1} outputs verified identical, {2} problems", matches, results->Count, mismatches);
		AnalysisForm^ f = gcnew AnalysisForm(d);
		f->Show(this);
	}

	// ======================================================================
	// Events
	// ======================================================================
	void OnImageChanged(Object^ sender, EventArgs^ e)
	{
		int i = imageCombo->SelectedIndex;
		if (i < 0 || i >= imagePaths->Count) return;
		ShowInput(imagePaths[i]);
		outputBox->Image = nullptr;
		outputCaption->Text = L"Output  \u2013  press Run";
		lastOutputPath = nullptr;
	}

	void OnBrowse(Object^ sender, EventArgs^ e)
	{
		OpenFileDialog^ dlg = gcnew OpenFileDialog();
		dlg->Title = "Choose an image";
		dlg->Filter = "Images (*.png;*.jpg;*.jpeg;*.bmp)|*.png;*.jpg;*.jpeg;*.bmp|All files (*.*)|*.*";
		if (root != nullptr) dlg->InitialDirectory = Path::Combine(root, "Data", "Input");
		if (dlg->ShowDialog(this) != System::Windows::Forms::DialogResult::OK) return;
		String^ path = Path::GetFullPath(dlg->FileName);
		int found = -1;
		for (int i = 0; i < imagePaths->Count; i++)
			if (String::Equals(imagePaths[i], path, StringComparison::OrdinalIgnoreCase)) found = i;
		if (found < 0)
		{
			imagePaths->Add(path);
			imageCombo->Items->Add(Path::GetFileName(path));
			found = imagePaths->Count - 1;
		}
		imageCombo->SelectedIndex = found;
	}

	void OnKernelChanged(Object^ sender, EventArgs^ e)
	{
		int k = Decimal::ToInt32(kernelNum->Value);
		if (k % 2 == 0)
		{
			kernelNum->Value = Decimal(k + 1 <= 31 ? k + 1 : 31);   // kernel size must be odd
			return;                                                   // ValueChanged fires again
		}
		UpdateKernelUi();
	}

	void OnPreset(Object^ sender, EventArgs^ e)
	{
		Button^ b = safe_cast<Button^>(sender);
		kernelNum->Value = Decimal(safe_cast<int>(b->Tag));
	}

	void OnVersionChanged(Object^ sender, EventArgs^ e)
	{
		if (rbSeq == nullptr || rbOmp == nullptr || rbMpi == nullptr || threadsNum == nullptr) return;   // still building
		UpdateVersionUi();
	}

	void OnOpenInput(Object^ sender, EventArgs^ e) { OpenFile(shownInputPath); }
	void OnOpenOutput(Object^ sender, EventArgs^ e) { OpenFile(lastOutputPath); }

	void OnOpenFolder(Object^ sender, LinkLabelLinkClickedEventArgs^ e)
	{
		if (root == nullptr) return;
		String^ dir = Path::Combine(root, "Data", "Output");
		try { Process::Start("explorer.exe", String::Format("\"{0}\"", dir)); }
		catch (Exception^) {}
	}

	void OnSaveCsv(Object^ sender, LinkLabelLinkClickedEventArgs^ e)
	{
		if (history->Items->Count == 0)
		{
			MessageBox::Show(this, "No runs yet.", "Save run history", MessageBoxButtons::OK, MessageBoxIcon::Information);
			return;
		}
		SaveFileDialog^ dlg = gcnew SaveFileDialog();
		dlg->Filter = "CSV file (*.csv)|*.csv";
		dlg->FileName = "hpf_runs.csv";
		if (root != nullptr) dlg->InitialDirectory = root;
		if (dlg->ShowDialog(this) != System::Windows::Forms::DialogResult::OK) return;
		System::Text::StringBuilder^ sb = gcnew System::Text::StringBuilder();
		sb->AppendLine("run,version,workers,image,size,kernel,time_ms,speedup,check");
		for (int i = history->Items->Count - 1; i >= 0; i--)   // oldest first
		{
			ListViewItem^ item = history->Items[i];
			for (int c = 0; c < item->SubItems->Count; c++)
			{
				if (c > 0) sb->Append(",");
				sb->Append(String::Concat("\"", item->SubItems[c]->Text->Replace("\"", "'"), "\""));
			}
			sb->AppendLine();
		}
		try { File::WriteAllText(dlg->FileName, sb->ToString()); }
		catch (Exception^ ex)
		{
			MessageBox::Show(this, ex->Message, "Save run history", MessageBoxButtons::OK, MessageBoxIcon::Error);
		}
	}

	// A step for one version; adds the project name to 'missing' if its exe is not built.
	RunStep^ MakeStep(String^ version, String^ image, int k, int threads, int procs, List<String^>^ missing)
	{
		String^ project = String::Concat("HPF_", version);
		String^ exe = Runner::FindExe(root, project);
		if (exe == nullptr)
		{
			if (!missing->Contains(project)) missing->Add(project);
			return nullptr;
		}
		RunStep^ s = gcnew RunStep();
		s->Version = version;
		s->ExePath = exe;
		s->WorkDir = Path::Combine(root, project);
		s->ImagePath = image;
		s->K = k;
		s->Threads = threads;
		s->Procs = procs;
		return s;
	}

	void OnAction(Object^ sender, EventArgs^ e)
	{
		RunMode mode = (RunMode)safe_cast<int>(safe_cast<Button^>(sender)->Tag);
		StartJob(mode);
	}

	void StartJob(RunMode mode)
	{
		if (worker->IsBusy || root == nullptr) return;
		int sel = imageCombo->SelectedIndex;
		if (sel < 0 || sel >= imagePaths->Count)
		{
			MessageBox::Show(this, "Choose an input image first.", "No image", MessageBoxButtons::OK, MessageBoxIcon::Information);
			return;
		}
		String^ image = imagePaths[sel];
		String^ version = CurrentVersion();
		int k = Decimal::ToInt32(kernelNum->Value);
		int threads = Decimal::ToInt32(threadsNum->Value);
		int procs = Decimal::ToInt32(procsNum->Value);
		List<String^>^ missing = gcnew List<String^>();

		RunJob^ job = gcnew RunJob();
		job->Mode = mode;
		job->Root = root;
		job->Repeats = Decimal::ToInt32(repeatsNum->Value);

		if (mode == RunMode::Single)
			job->Steps->Add(MakeStep(version, image, k, threads, procs, missing));
		else if (mode == RunMode::Kernels)
		{
			array<int>^ ks = { 3, 5, 7, 9 };
			for each (int kk in ks) job->Steps->Add(MakeStep(version, image, kk, threads, procs, missing));
		}
		else if (mode == RunMode::Versions)
		{
			job->Steps->Add(MakeStep("Sequential", image, k, 1, 1, missing));
			job->Steps->Add(MakeStep("OpenMP", image, k, threads, 1, missing));
			job->Steps->Add(MakeStep("MPI", image, k, 1, procs, missing));
		}
		else if (mode == RunMode::Scaling)
		{
			array<int>^ counts = { 1, 2, 4, 8 };
			job->Steps->Add(MakeStep("Sequential", image, k, 1, 1, missing));
			for each (int t in counts) job->Steps->Add(MakeStep("OpenMP", image, k, t, 1, missing));
			for each (int p in counts) job->Steps->Add(MakeStep("MPI", image, k, 1, p, missing));
		}
		else   // AllImages
		{
			for each (String^ f in Runner::ListImages(Path::Combine(root, "Data", "Input")))
				job->Steps->Add(MakeStep(version, f, k, threads, procs, missing));
		}

		if (missing->Count > 0)
		{
			MessageBox::Show(this, String::Format(
				"Not built yet: {0}.exe\n\nIn Visual Studio choose Release and x64, then Build > Build Solution.",
				String::Join(".exe, ", missing->ToArray())),
				"Program not built", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}
		if (job->Steps->Count == 0) return;

		currentJob = job;
		jobResults = gcnew List<RunResult^>();
		SetBusy(true, StepText(job, 0));
		worker->RunWorkerAsync(job);
	}

	String^ StepText(RunJob^ job, int i)
	{
		RunStep^ s = job->Steps[i];
		String^ prefix = job->Steps->Count > 1 ? String::Format("Step {0} of {1}:  ", i + 1, job->Steps->Count) : Theme::Str("");
		return String::Format(L"{0}Running {1} ({2}) on {3}, k = {4}\u2026", prefix, s->Version, s->WorkersText(), s->ImageName(), s->K);
	}

	// background thread: only runs the programs, never touches the window
	void OnDoWork(Object^ sender, DoWorkEventArgs^ e)
	{
		BackgroundWorker^ w = safe_cast<BackgroundWorker^>(sender);
		RunJob^ job = safe_cast<RunJob^>(e->Argument);
		for (int i = 0; i < job->Steps->Count; i++)
		{
			RunResult^ r = Runner::RunOne(job, job->Steps[i]);
			w->ReportProgress((i + 1) * 100 / job->Steps->Count, r);
			if (!r->Ok && job->Mode != RunMode::AllImages) break;   // stop on error (all images: carry on)
		}
	}

	void OnProgress(Object^ sender, ProgressChangedEventArgs^ e)
	{
		RunResult^ r = safe_cast<RunResult^>(e->UserState);
		jobResults->Add(r);
		ShowResult(currentJob, r);
		int next = jobResults->Count;
		if (next < currentJob->Steps->Count)
		{
			statusLabel->Text = StepText(currentJob, next);
			statusLabel->ForeColor = Theme::Text();
		}
	}

	void OnCompleted(Object^ sender, RunWorkerCompletedEventArgs^ e)
	{
		SetBusy(false, "Done");
		if (e->Error != nullptr)
		{
			MessageBox::Show(this, e->Error->Message, "Run failed", MessageBoxButtons::OK, MessageBoxIcon::Error);
			return;
		}
		bool allOk = jobResults->Count == currentJob->Steps->Count;
		for each (RunResult^ r in jobResults) if (!r->Ok) allOk = false;
		statusLabel->Text = allOk ? String::Format("Done  -  {0} run(s) finished", jobResults->Count)
		                          : Theme::Str("A run failed: see the Program output tab");
		statusLabel->ForeColor = allOk ? Theme::Success() : Theme::Danger();

		if (currentJob->Mode != RunMode::Single && jobResults->Count > 0 && inputBitmap != nullptr)
			ShowAnalysis(currentJob, jobResults);
	}
};

}
