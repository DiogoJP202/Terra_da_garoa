// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "TDGInterfaceComponent.generated.h"

class ATDGCharacter;
class ATDGGoal;
class ATDGInspectionStage;
class ATDGPlayerController;
class UImage;
class USoundBase;
class UTDGCodeLockScreen;
class UTDGDocumentDefinition;
class UTDGDocumentsScreen;
class UTDGEndScreen;
class UTDGHudWidget;
class UTDGInspectionScreen;
class UTDGInventoryScreen;
class UTDGObjectDefinition;
class UTDGPauseScreen;
class UTDGPuzzleComponent;
class UTDGScreen;
class UTDGStartScreen;
enum class ETDGCondition : uint8;
struct FTDGInspectionView;
struct FTDGInteractionResult;

/**
 * Tudo o que o jogador vê por cima do jogo. É o único que abre telas, e por isso o único que para o
 * mundo, mostra o cursor e tira e devolve os controles. Se uma tecla ficar presa depois de um menu,
 * a causa está aqui.
 *
 * Escuta o que o personagem faz e mostra. Os objetos do jogo não o conhecem.
 */
UCLASS(ClassGroup = (TDG))
class UTDGInterfaceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Passa a mostrar o que este personagem faz. Nulo deixa de mostrar. */
	void Follow(ATDGCharacter* InBody);

	/** Falso se nenhuma tela pode abrir agora, ou se este mapa não tem a tela. */
	bool OpenItems();

	/** Mostra este papel, ou o último visto. */
	bool OpenDocuments(const UTDGDocumentDefinition* Document = nullptr);

	/** Um objeto de perto. Aberto a partir do inventário, "Voltar" leva de volta a ele. */
	bool OpenInspection(const UTDGObjectDefinition& Object);

	/** As rodas de números de um cadeado. */
	bool OpenCodeLock(UTDGPuzzleComponent& Puzzle);

	bool OpenPause();

	/** Volta ao jogo. */
	void Close();

	bool IsOpen() const { return Screen != nullptr; }
	UTDGScreen* GetScreen() const { return Screen; }
	UTDGHudWidget* GetHud() const { return Hud; }

	/** A frase vai para a tela do jogo, e o que houver para mostrar abre. */
	void ShowResult(const FTDGInteractionResult& Result);
	void ShowMessage(const FText& Message);

	/** O que falta fazer neste mapa. Vazio em um mapa sem objetivo. */
	FText GetObjective() const;

	/**
	 * Enquanto alguém bloqueia, nenhuma tela abre, e a que estiver aberta se fecha. É para quem já
	 * tem o jogador ocupado: uma ligação, a captura, a troca de mapa.
	 */
	void Block(const UObject& Reason);
	void Unblock(const UObject& Reason);
	bool IsBlocked() const;

	/** Fotografa o objeto no estúdio e põe a foto nesta imagem, no tamanho do pincel dela. */
	void ShowObject(UImage& Where, const UTDGObjectDefinition& Object, const FTDGInspectionView& View);

	/** O estúdio deste mapa. Nulo até a primeira foto. */
	ATDGInspectionStage* GetStage() const { return Stage; }

	void PlayMove() const { Play(MoveSound); }
	void PlayConfirm() const { Play(ConfirmSound); }
	void PlayRefuse() const { Play(RefuseSound); }
	void PlayPaper() const { Play(PaperSound); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** A tela desta classe, criada na primeira vez e guardada. */
	template <typename T>
	T* Prepare(TSubclassOf<T> Class);

	bool Show(UTDGScreen* NewScreen);
	void TakeControls();
	void GiveControlsBack();

	/** Tudo nasceu e está no lugar. Quem acabou de abrir o jogo escolhe entre continuar e começar. */
	void HandleWorldReady();

	/** Mostra o final. Se algo ocupa o jogador na chegada, mostra assim que ele estiver livre. */
	void HandleGoalReached();

	/** Diz o objetivo quando ele muda, e uma vez a quem chega. */
	void AnnounceObjective();

	void HandleInteracted(AActor& Target, const FTDGInteractionResult& Result);

	/** Quem está preso ou caído não abre o inventário. */
	UFUNCTION()
	void HandleIncapacitated(bool bIncapacitated);

	UFUNCTION()
	void HandleHealthChanged(float Previous, float Now);

	UFUNCTION()
	void HandleConditionChanged(ETDGCondition Previous, ETDGCondition Now);

	void UpdatePrompt();
	void Play(USoundBase* Sound) const;

	ATDGPlayerController& GetPlayer() const;

	/** Vazia, o mapa usa outra coisa: os mapas de protótipo têm o HUD antigo. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGHudWidget> HudClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGInventoryScreen> ItemsClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGDocumentsScreen> DocumentsClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGInspectionScreen> InspectionClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGCodeLockScreen> CodeLockClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<ATDGInspectionStage> StageClass;

	/** Vazia, a partida começa assim que o mapa abre. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGStartScreen> StartClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGPauseScreen> PauseClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	TSubclassOf<UTDGEndScreen> EndClass;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Sound")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Sound")
	TObjectPtr<USoundBase> CloseSound;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Sound")
	TObjectPtr<USoundBase> MoveSound;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Sound")
	TObjectPtr<USoundBase> ConfirmSound;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Sound")
	TObjectPtr<USoundBase> RefuseSound;

	UPROPERTY(EditDefaultsOnly, Category = "TDG|Sound")
	TObjectPtr<USoundBase> PaperSound;

	/** Clarão de quem se fere. O alfa é a força dele. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG")
	FLinearColor HurtColor = FLinearColor(0.35f, 0.01f, 0.f, 0.6f);

	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float HurtSeconds = 0.8f;

	/** Quanto a tela leva para escurecer quando o jogador morre. */
	UPROPERTY(EditDefaultsOnly, Category = "TDG", meta = (ClampMin = "0", Units = "s"))
	float DeathFadeSeconds = 1.5f;

	UPROPERTY(Transient)
	TObjectPtr<UTDGHudWidget> Hud;

	/** A tela aberta, ou nulo. */
	UPROPERTY(Transient)
	TObjectPtr<UTDGScreen> Screen;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UClass>, TObjectPtr<UTDGScreen>> Screens;

	UPROPERTY(Transient)
	TObjectPtr<ATDGInspectionStage> Stage;

	/** O objeto que está no estúdio. */
	TWeakObjectPtr<const UTDGObjectDefinition> StagedObject;

	TWeakObjectPtr<ATDGCharacter> Body;
	TWeakObjectPtr<ATDGGoal> Goal;

	/** O último objetivo dito ao jogador. */
	FText Announced;

	/** O jogador chegou ao objetivo e ainda não viu o final. */
	bool bEndWaits = false;

	TSet<TWeakObjectPtr<const UObject>> Blockers;
};
