#include "BWHUD.h"
#include "BWGameMode.h"
#include "BWDirector.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
void ABWHUD::DrawHUD()
{
    Super::DrawHUD();auto* Mode=GetWorld()->GetAuthGameMode<ABWGameMode>();if(!Mode||!Mode->Director||!Canvas) return;
    const auto& Sim=Mode->Director->Sim;FLinearColor Teal(0.2f,0.9f,0.75f),Amber(1,0.65f,0.3f);
    DrawRect(FLinearColor(0.02f,0.05f,0.06f,0.85f),20,20,700,128);
    DrawText(TEXT("BRACKWATER / MORROW QUAY"),Teal,38,32,nullptr,1.5f);
    DrawText(UTF8_TO_TCHAR(Sim.mission_text()),Amber,38,65);
    DrawText(UTF8_TO_TCHAR(Sim.objective_text()),FLinearColor::White,38,93);
    DrawText(FString::Printf(TEXT("%d m  |  %d OM  |  Munition %d  |  Gesundheit %.0f"),static_cast<int>(bw::length(Sim.objective()-Sim.player.position)),Sim.player.money,Sim.player.ammo,Sim.player.health),Teal,38,119);
    DrawText(FString::Printf(TEXT("FAHNDUNG %d / %s"),Sim.wanted.level(),Sim.wanted.state==bw::SearchState::Pursuit?TEXT("SICHTKONTAKT"):Sim.wanted.level()>0?TEXT("SUCHE"):TEXT("FREI")),Amber,Canvas->SizeX-340,32);
    if(Sim.notification_timer>0) DrawText(UTF8_TO_TCHAR(Sim.notification.c_str()),FLinearColor::White,38,Canvas->SizeY-120);
    DrawText(UTF8_TO_TCHAR(Sim.prompt()),Teal,Canvas->SizeX*0.4f,Canvas->SizeY-180);
    DrawText(TEXT("WASD Bewegung/Fahrt | E Aktion | Shift Sprint | Space Bremse | LMB Schuss | Q Nahkampf | F5/F9 Checkpoint | R Neustart"),FLinearColor::White,38,Canvas->SizeY-45);
    DrawLine(Canvas->SizeX/2-5,Canvas->SizeY/2,Canvas->SizeX/2+5,Canvas->SizeY/2,FLinearColor::White);
}
