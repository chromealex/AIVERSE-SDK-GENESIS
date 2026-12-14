<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

**[Morphospace 1.0 · 절차적 신체 구조와 골격이 포함된 GLB 내보내기](docs/morphospace-contract.md)**

1단계 시제품입니다. Q1 검수는 아직 완료되지 않았습니다. [품질 기준](docs/morphospace-q1.md)을 참조하세요.

**[지구 환경에서의 모델 검증과 화학 원소](docs/earth.md)** · **[행성의 진화와 지구 대조 실험](docs/planet-history.md)**

**[행성과 생명의 공진화 · 초기 O₂ 없음](docs/coevolution.md)**

**[행성 목록과 대기층](docs/planets.md)** · **[내부 기관과 에너지 소비](docs/physiology.md)**

**[몸 구조의 진화](docs/origins.md)** · **[같은 초기 개체군을 여섯 행성에서 비교](docs/biosphere.md)** · **[공통 조상 대조 실험](docs/fauna.md)** · **[행성 조건에서 생물 한 세트로](docs/world.md)**

GENESIS는 텍스처가 있는 GLB 모델과 PNG 이미지를 생성합니다. Origins는 환경에 따라 몸의 대칭성, 섭식 방식, 부속지 수가 어떻게 달라지는지 모의합니다. 갤러리에는 기존 식물, 동물, 옷을 입은 성인 모델의 변형도 있습니다.

[![몸 구조의 진화](docs/origins/worlds.png)](docs/origins.md)

[식물 10종 · 동물 10종 · 인물 10명](docs/collection.md) · [절차적 나무 생성](docs/growth.md) · [대기 조성과 자연 선택](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## 설치

게임 프로젝트에서 아래 명령을 실행하고 game.json에 JSON 블록을 추가한 후 aiversebuild로 다시 빌드하세요.

```sh
git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
```

```json
{"plugins":{"genesis":{}}}
```

## 사용법

generate를 호출하면 변형 매개변수를 계산합니다. 호스트가 pump()를 통해 JSON 응답을 전달합니다. GLB와 PNG 출력은 오프라인 예제를 참조하세요.

```cpp
#include "engine/platform/Plugins.h"
#include <iostream>

void experiment() {
    aiverse::plugins::call("genesis", "generate",
        R"({"lineage":"deer","gravityMilliG":1000,"generations":192})",
        [](const aiverse::plugins::Result& r) {
            std::cout << (r.ok ? r.data : r.error) << '\n';
        });
}
```

[GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## 제한 사항 및 라이선스

macOS와 Metal에서 테스트했습니다. 정적 자세만 지원합니다. 사실감은 원본과 조명에 따라 달라집니다. 원본 모델 30개는 CC0입니다. SDK 코드 라이선스는 아직 정해지지 않았습니다.
