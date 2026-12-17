#pragma once

//////////////////////////////////////////////////////////////////////////////
//
// KMCannon 로드 진입점   (대포 · 발사 FX 모듈을 프로젝트에 "꽂는" 곳)
//
//  호스트 프로젝트의 GameProjectLoader.cpp 의 LoadClassRegist() 안에서 부름
//    Loader_KMCannon::RegisterClasses();
//
//  에셋은 코드가 아니라 호스트 프로젝트의 Assets/GameAssets.json (Manifest) 에 적음
//    모듈 에셋은 종류별 폴더 안의 KM 하위 폴더에 있음 (Assets/Texture/KM, Assets/Material/KM ...)
//    다른 프로젝트로 옮길 때 : Assets/*/KM 폴더들을 복사하고, GameAssets.json 의 "KM/..." 경로 항목을 함께 옮김
//
//  클래스를 추가 / 수정할 때는 Loader_KMCannon.cpp 만 고침 → 호스트 코드는 그대로
//
namespace Loader_KMCannon
{
	void RegisterClasses();	//레벨 JSON 의 "class" 이름 → C++ 클래스 연결
}
