// Terra da Garoa

#include "Documents/TDGDocumentsComponent.h"

#include "Algo/Count.h"
#include "Documents/TDGDocumentDefinition.h"

const FTDGOwnedDocument* UTDGDocumentsComponent::Find(const UTDGDocumentDefinition* Document) const
{
	return Document ? Documents.FindByPredicate([Document](const FTDGOwnedDocument& Each) { return Each.Document == Document; }) : nullptr;
}

bool UTDGDocumentsComponent::Add(UTDGDocumentDefinition& Document)
{
	if (Has(&Document))
	{
		return false;
	}
	Documents.Add({ &Document, false });
	OnChanged.Broadcast();
	return true;
}

bool UTDGDocumentsComponent::IsRead(const UTDGDocumentDefinition* Document) const
{
	const FTDGOwnedDocument* Owned = Find(Document);
	return Owned && Owned->bRead;
}

void UTDGDocumentsComponent::MarkRead(const UTDGDocumentDefinition* Document)
{
	FTDGOwnedDocument* Owned = const_cast<FTDGOwnedDocument*>(Find(Document));
	if (Owned && !Owned->bRead)
	{
		Owned->bRead = true;
		OnChanged.Broadcast();
	}
}

int32 UTDGDocumentsComponent::CountUnread() const
{
	return Algo::CountIf(Documents, [](const FTDGOwnedDocument& Each) { return !Each.bRead; });
}

void UTDGDocumentsComponent::Restore(const TArray<FTDGOwnedDocument>& Saved)
{
	Documents.Reset();
	for (const FTDGOwnedDocument& Each : Saved)
	{
		if (Each.Document && !Has(Each.Document))
		{
			Documents.Add(Each);
		}
	}
	OnChanged.Broadcast();
}
