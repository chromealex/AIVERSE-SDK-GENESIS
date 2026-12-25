<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/independent-on-dark.svg">
  <img src="brand/independent-on-light.svg" alt="GENESIS for AIVERSE ENGINE" width="520">
</picture>

[English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Deutsch](README.de.md) · [Français](README.fr.md)

# AIVERSE GENESIS SDK

행성 매개변수를 정하면 세계가 스스로 생물을 키웁니다. 개체군은 중력, 대기, 빛, 기후 속에서 진화하고 GENESIS는 식물과 동물의 레시피를 돌려줍니다.

**[Morphospace 1.0 · 절차적 신체 구조와 골격이 포함된 GLB 내보내기](docs/morphospace-contract.md)**

1단계 시제품입니다. Q1 검수는 아직 완료되지 않았습니다. [품질 기준](docs/morphospace-q1.md)을 참조하세요.

[현황](STATUS.md) · [로드맵](ROADMAP.md)

**[몸 구조의 진화](docs/origins.md)** · **[같은 초기 개체군을 여섯 행성에서 비교](docs/biosphere.md)** · **[공통 조상 대조 실험](docs/fauna.md)** · **[행성 조건에서 생물 한 세트로](docs/world.md)** · **[내부 기관과 에너지 소비](docs/physiology.md)**

GENESIS는 텍스처가 있는 GLB 모델과 PNG 이미지를 생성합니다. Origins는 환경에 따라 몸의 대칭성, 섭식 방식, 부속지 수가 어떻게 달라지는지 모의합니다. 갤러리에는 기존 식물, 동물, 옷을 입은 성인 모델의 변형도 있습니다.

[![몸 구조의 진화](docs/origins/worlds.png)](docs/origins.md)

[식물 10종 · 동물 10종 · 인물 10명](docs/collection.md) · [절차적 나무 생성](docs/growth.md) · [대기 조성과 자연 선택](docs/atmosphere.md) · [0.5 g · 1 g · 2 g](docs/gallery.md) · [C++ API](src/Genesis.h) · [GLB + PNG](docs/model.md)

[![Tree](docs/gallery/tree-1000.png)](docs/gallery.md) | [![Deer](docs/gallery/deer-1000.png)](docs/gallery.md) | [![Human](docs/gallery/human-1000.png)](docs/gallery.md)
:---:|:---:|:---:
4.72 m | 1.66 m | 1.76 m

## 설치

게임 프로젝트에서 아래 명령을 실행하고 game.json에 JSON 블록을 추가한 후 aiversebuild로 다시 빌드하세요.

```sh
# 6 MB, docs/package.md
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/chromealex/AIVERSE-SDK-GENESIS.git plugins/genesis
git -C plugins/genesis show HEAD:tools/package/sdk.txt | git -C plugins/genesis sparse-checkout set --no-cone --stdin
git -C plugins/genesis checkout
```

```json
{"plugins":{"genesis":{}}}
```

## 사용법

행성 매개변수와 디자이너 브리프로 world를 호출합니다. "schema" 키로 코드가 기대하는 응답 버전을 고정할 수 있습니다. 호스트가 pump()를 통해 JSON 응답을 전달합니다. GLB와 PNG 출력은 오프라인 예제를 참조하세요.

```cpp
#include "engine/platform/Plugins.h"
#include <iostream>

void experiment() {
    aiverse::plugins::call("genesis", "world",
        R"({"preset":"earth","seed":7,"schema":29,"creatures":[{"role":"grazer"}]})",
        [](const aiverse::plugins::Result& r) {
            std::cout << (r.ok ? r.data : r.error) << '\n';
        });
}
```

[개발자 가이드](docs/guide.md) · [API](docs/api.md) · [게임 템플릿](templates/planet-game/README.md) · [예제 게임](examples/game/README.md) · [GLB + PNG](docs/model.md) · [plugin.json](plugin.json)

## 제한 사항 및 라이선스

Linux, macOS, Windows에서 테스트했습니다. 몸체에는 걷기, 달리기, 수영, 비행 클립이 있습니다. 사실감은 원본과 조명에 따라 달라집니다. 원본 모델 30개는 CC0입니다. SDK는 Apache-2.0 라이선스로 배포되며, 이를 사용해 만든 게임은 판매할 수 있습니다. 사이트와 그 장면, 모델, 이미지는 비상업적 용도로만 사용할 수 있습니다(PolyForm Noncommercial 1.0.0, CC BY-NC 4.0). [paper/](paper)의 논문과 데이터는 CC BY 4.0을 따릅니다. 폴더별 구분은 [LICENSE](LICENSE)에 있으며, 상업적 이용 허가는 [issue](https://github.com/chromealex/AIVERSE-SDK-GENESIS/issues)로 문의하세요. 제3자의 지도, 데이터, 모델에는 각각의 조건이 적용됩니다([NOTICE](NOTICE)). GENESIS와 AIVERSE의 이름과 로고는 라이선스에 포함되지 않습니다. Virtual Earth 연구 트랙은 SDK에서 분리되어 동결되었습니다.
