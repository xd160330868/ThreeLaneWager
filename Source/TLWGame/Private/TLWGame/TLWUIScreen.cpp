#include "TLWGame/TLWUIScreen.h"

#include "TLWGame/TLWUIStackSubsystem.h"

void UTLWUIScreen::RequestClose()
{
	if (OwningStack != nullptr)
	{
		OwningStack->PopScreen(this);
	}
}
