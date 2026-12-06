
#include "MainForm.h"

using namespace System;
using namespace System::Drawing;
using namespace System::Windows::Forms;

[STAThread]
int main(array<String^>^ args)
{
	Application::EnableVisualStyles();
	Application::SetCompatibleTextRenderingDefault(false);

	
	Graphics^ g = Graphics::FromHwnd(IntPtr::Zero);
	HPFGui::Theme::Scale = g->DpiX / 96.0f;
	delete g;

	Application::Run(gcnew HPFGui::MainForm());
	return 0;
}
