# ProjectUR — 데디케이티드 서버 권위 멀티플레이 RPG

클라이언트의 빠른 조작 반응성과 서버 권위의 전투를 구현한 멀티플레이 RPG 게임입니다.

UE GAS를 활용해 스킬과 상태 관리를 구현하고, 전투 판정과 네트워크 지연 보정을 구현했습니다.

[PDF 문서](https://github.com/expx2/ProjectUR/blob/main/Docs/ProjectUR.pdf)

## 플레이 영상

<a href="https://youtu.be/U3yrNprBXRI">
  <img src="https://img.youtube.com/vi/U3yrNprBXRI/sddefault.jpg" alt="플레이 영상 (YouTube)" width="480">
</a>

이미지 클릭 시 YouTube로 이동합니다.

> 서버와 클라이언트 패키징 후, AWS 서버 환경에서 PC 2대로 멀티플레이 테스트

## 핵심 구현

- [타겟 선택과 자동 이동을 포함한 어빌리티 활성화 구조](#타겟-선택과-자동-이동을-포함한-어빌리티-활성화-구조)
  - 액티브 어빌리티의 타겟팅 정책과 그에 따른 타겟 선택 및 사거리 진입 후 활성화 구조 설계
  - 타겟 선택과 자동 이동을 `PlayerController`의 책임으로 분리하여 실제 스킬 사용 이전에 발생하는 어빌리티 차단/취소 문제 해결
  - 빠른 조작 반응성을 위한 클라이언트의 즉각적인 자동 이동과 서버에서의 유효성 검증 및 실패에 따른 취소
- [액션 조합을 통한 데이터 기반 스킬 시스템](#액션-조합을-통한-데이터-기반-스킬-시스템)
  - 타격, 이동, 애니메이션 실행 등의 개별 동작을 독립적인 액션으로 구현하고 BP에서 조합하여 스킬을 제작할 수 있도록 설계
  - 어빌리티의 생명주기, 개별 동작의 구현, 실행 및 상태 관리의 책임 분리
  - C++ 추가 구현 없이 기존 액션의 조합만으로 신규 스킬 5종 제작
- [클라이언트 예측 기반 어빌리티의 네트워크 지연 보정](#클라이언트-예측-기반-어빌리티의-네트워크-지연-보정)
  - 클라이언트 예측 실행에 따른 서버와 클라이언트 간 스킬 동작 시점의 차이를 줄이기 위한 지연 보정 구현
  - 평균 RTT 기반 보정과 클라이언트 실행 시간 기반 보정의 정확도 비교 검증 테스트 진행
  - 보정 정확도와 추가 데이터 전송 비용 및 데이터 신뢰성을 고려하여 평균 RTT 기반 보정 방식 채택
- [물리 쿼리와 범위 필터링을 통한 다양한 공격 범위 지원](#물리-쿼리와-범위-필터링을-통한-다양한-공격-범위-지원)
  - 원, 부채꼴, 도넛, 도넛 부채꼴, 사각형의 5가지 범위에 대한 충돌 판정 지원
  - 물리 쿼리를 이용한 후보 검출과 대상의 충돌체 크기를 고려한 범위 필터링
  - 3D 환경에서 Sphere 이용 시 발생하는 수평 거리에 따른 충돌 판정 문제와 Cylinder 형태의 충돌 판정을 통한 해결

## 상세 기술

### 액티브 어빌리티

액티브 어빌리티는 사용자가 입력을 통해 직접 사용하는 어빌리티로 &lt;아이온2&gt;의 전투 시스템을 참고하여 구현했다.  
빠른 조작 반응성을 위해 `LocalPredicted` 실행 정책을 사용한다.

- ### 연계 스킬을 위한 어빌리티 선택

  여러 RPG 게임에선 특정 스킬을 사용한 후 이어지는 후속 스킬을 사용할 수 있는 연계 스킬을 지원한다.  
  레퍼런스 게임인 &lt;아이온2&gt;에서는 연계 스킬과 더불어 하나의 스킬 슬롯에 여러 스킬을 등록하고 순차적으로 사용할 수 있는 기능도 제공한다.

  <img src="https://github.com/user-attachments/assets/24a506ec-f608-4102-95de-253dd4365524" alt="아이온2의 스킬 슬롯 배치 시스템">

  *&lt;아이온2&gt;의 스킬 슬롯 배치 시스템*

  두 기능은 하나의 스킬 슬롯에서 사용 조건에 따라 서로 다른 스킬을 사용한다는 구조적 공통점이 있다.  
  프로젝트에서 스킬 배치를 지원하지 않지만, 이러한 구조를 참고하여 연계 스킬 시스템을 설계했다.

  하나의 입력에 여러 어빌리티의 등록을 허용하며, 입력 시 등록된 어빌리티 중 조건에 맞는 하나를 선택하여 활성화를 시도한다.

  > 연계 스킬의 후속 스킬은 설명 및 아이콘 등의 정보가 다르고,  
  > 연계 사이에 다른 스킬을 사용하는 플레이를 지원하기 위해 별도의 어빌리티로 분리했다.

  ***어빌리티 선택 조건과 활성화 조건의 분리***

  프로젝트의 어빌리티는 `Lyra 프로젝트`를 참고한 어빌리티 태그 관계 매핑(AbilityTagRelationshipMapping)을 통해 태그 기반의 공통 활성화 조건과 어빌리티 간 차단/취소 관계를 관리한다.

  하지만 활성화 조건을 어빌리티 선택에도 그대로 사용하면, 다른 어빌리티의 활성화처럼 스킬 슬롯의 선택 결과에 영향을 주지 않아야 할 조건까지 선택에 관여하게 된다.

  이에 실제 활성화 조건과 별도로 선택 조건 검사 함수를 구현했다.

  선택 시에는 쿨다운이나 연계에 필요한 태그 등 개별 어빌리티의 조건을 검사하고, 태그 관계 매핑에 따른 공통 차단 조건은 제외했다.

  또한 레퍼런스 게임의 동작을 참고해 자원(마나) 부족 검사도 선택 조건에서 제외했다.  
  자원이 부족하더라도 선택된 어빌리티를 유지하고, 실제 활성화 시도 시 실패 사유를 안내하도록 했다.

  ***우선순위 기반 어빌리티 선택***

  각 액티브 어빌리티에 우선순위를 설정하고, 선택 조건을 만족하는 어빌리티 중 가장 높은 우선순위를 가진 하나를 선택한다.  
  조건을 만족하는 어빌리티가 없을 경우, 슬롯 표시와 실패 사유 안내를 위해 Fallback으로 우선순위가 가장 높은 어빌리티를 선택한다.

  _관련 코드_
  - [URGameplayAbility_ActiveAbility](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/AbilitySystem/GameplayAbility/URGameplayAbility_ActiveAbility.h): 액티브 어빌리티 클래스
  - [UURGameplayAbility_ActiveAbility::DoesAbilitySatisfyTagRequirementsToSelect()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/AbilitySystem/GameplayAbility/URGameplayAbility_ActiveAbility.cpp#L321): 어빌리티 선택 조건 검사 함수
  - [UURAbilitySystemComponent::ResolveCurrentAbilityForInput()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/AbilitySystem/URAbilitySystemComponent.cpp#L233): 어빌리티 선택 함수

- ### 타겟 선택과 자동 이동을 포함한 어빌리티 활성화 구조

  ***타겟팅 정책과 활성화 방식***

  &lt;아이온2&gt;의 액티브 스킬은 타겟을 지정해야 사용할 수 있는 타겟팅 스킬과 타겟 없이 사용할 수 있는 논타겟팅 스킬로 나뉜다.  
  다만 일부 논타겟팅 스킬은 지정된 타겟이 있으면 타겟팅 스킬처럼 동작한다.  
  이러한 동작을 구현하기 위해 액티브 어빌리티의 타겟팅 정책을 구분했다.

  | 정책 | 타겟 있음 | 타겟 없음 |
  | --- | --- | --- |
  | Targeting | 사거리 진입 후 활성화 | 활성화 불가 |
  | NonTargetingWithTarget | 사거리 진입 후 활성화 | 즉시 활성화 |
  | NonTargeting | 즉시 활성화 | 즉시 활성화 |
  | Range | 활성화 후 위치 지정 | 활성화 후 위치 지정 |

  타겟을 필수로 하지 않는 정책이어도 지정된 타겟이 있을 경우 제한된 수의 대상 선정에서 우선순위에 활용하므로, 활성화 시 타겟 정보를 가져야 한다.

  ***초기 어빌리티 활성화 구조의 문제점과 개선***

  초기에는 어빌리티 활성화 후, 어빌리티 내부에서 실행 단계를 나눠 타겟 선택과 자동 이동을 진행하도록 구현했다.  
  하지만 이 방식은 어빌리티가 일단 활성화되어 행동을 진행하기 때문에, 실제 스킬 사용 구간과 어빌리티의 활성화 구간이 일치하지 않게 된다.

  이에 따라 타겟 선택과 자동 이동의 동작 및 검증 실패로 인해 실제 스킬을 사용하지 않는 상황 혹은 이동이 진행 중인 상황에도 활성화 태그가 부여되고, 다른 어빌리티를 차단하거나 취소하는 문제가 있었다.

  <img src="https://github.com/user-attachments/assets/fc30b805-9dbe-4db2-969c-dc160aaa5cf5" alt="초기 어빌리티 활성화 구조">

  이를 해결하기 위해 타겟 선택과 자동 이동을 `PlayerController`에서 담당하도록 분리했다.

  이때 컨트롤러에서 선택한 타겟의 정보를 어빌리티에 전달하기 위해 `TryActivateAbility()` 대신 타겟 정보를 `FGameplayEventData`에 담아 `TriggerAbilityFromGameplayEvent()`로 어빌리티를 활성화하도록 구현했다.

  이를 통해 어빌리티의 활성화 구간과 실제 스킬 사용 구간을 일치시켜 실제 스킬 사용 이전에는 어빌리티의 활성화 태그와 차단 및 취소 관계가 적용되지 않도록 개선했다.

  <img src="https://github.com/user-attachments/assets/f16ba582-6108-4951-b0d0-ec89e6fb4154" alt="개선된 어빌리티 활성화 구조">

  _관련 코드_
  - [AURGamePlayerController::TryActivateAbility()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Player/URGamePlayerController_Ability.cpp#L17): 플레이어 컨트롤러에서 타겟 선택과 자동 이동 요청/어빌리티 트리거 함수

  ***클라이언트에서의 자동 이동 수행***

  액티브 어빌리티는 `LocalPredicted` 실행 정책을 사용하여 입력에 즉시 반응하도록 구현했다.  
  그러나 자동 이동을 서버에서 시작할 경우 이동 시작까지 지연이 발생하여 어빌리티의 실행 정책을 통해 확보하고자 한 조작 반응성이 저하된다.

  이에 `bAllowClientSideNavigation` 설정을 통해 클라이언트에서 자동 이동을 수행하도록 했다.

  ***자동 이동 요청에 대한 서버 검증***

  자동 이동을 클라이언트에서 시작하지만, 서버에서도 자동 이동 시작의 유효성을 검사할 필요가 있다.  
  이동 시작 시 RPC를 통해 어빌리티와 타겟 정보를 전달하고 서버에서 검증한다.

  다만 클라이언트에서는 이동을 하며 반복해서 유효성을 검사하지만, 서버에선 시작 시 1회만 하도록 했는데, 이는 도착 후 어빌리티 활성화 시점에 어빌리티 활성화에 대한 검증을 따로 진행하므로, 이동 중 반복 검사를 생략해 서버의 검사 비용을 줄일 수 있다고 판단했기 때문이다.

  이는 유효하지 않은 어빌리티 활성화는 막지만, 유효하지 않은 대상을 향한 접근은 허용할 수 있다.  
  최적화와 신뢰성의 트레이드오프로, 필요할 경우 서버에서 일정 간격으로 검사를 반복하는 방식으로 절충할 수 있는 부분이라 생각한다.

  ***서버 검증 실패에 따른 자동 이동 취소***

  서버에서 자동 이동의 유효성 검증에 실패하면 클라이언트에게 알려 동일한 어빌리티 사용을 위해 자동 이동 중일 경우 자동 이동을 취소한다.

  추가적으로 RequestID를 통해 동일 요청일 경우에만 취소하는 방식을 검토했다.  
  하지만 클라이언트가 서버의 실패 응답을 받기 전 이동 요청을 반복 갱신하면, 이전 요청의 실패 응답이 무시되어 유효하지 않은 동작이 계속 유지될 가능성이 있다고 판단했다.

  이에 RequestID를 사용하지 않았는데, 이 방식은 이전 요청의 실패가 이후 새로 시작한 정상 요청을 취소할 수 있다는 문제가 있다.  
  하지만 정상 요청이 불필요하게 취소되는 문제보다 반복적인 요청 갱신으로 유효하지 않은 동작이 유지되는 상황의 위험이 더 크다고 판단해 이 방식을 선택했다.

  <img src="https://github.com/user-attachments/assets/24bf37aa-8d0e-462c-8165-b0b2f844b0aa" alt="RequestID 사용 및 미사용 시 발생할 수 있는 문제">

  _관련 코드_
  - [AURGamePlayerController::SetPendingAbilityAndMoveToTarget()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Player/URGamePlayerController_Ability.cpp#L237): 자동 이동 시작 함수
  - [AURGamePlayerController::ServerSetPendingAbility()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Player/URGamePlayerController_Ability.cpp#L296): 서버에서의 자동 이동 검증 함수
  - [AURGamePlayerController::ClientKillPendingAbility()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Player/URGamePlayerController_Ability.cpp#L345): 서버에서의 검증 실패에 따른 이동 취소 함수

- ### 액션 조합을 통한 데이터 기반 스킬 시스템

  MMORPG 게임에서 스킬의 동작은 상대적으로 정형화되어 있다고 생각한다.  
  또한 언리얼 엔진은 Blueprint라는 강력한 도구를 제공하므로, 데이터를 조합해 새로운 스킬을 빠르게 제작하고 테스트할 수 있는 데이터 기반 시스템이 장르와 엔진 특성에 잘 맞는다고 생각했다.

  이에 데이터를 조합하여 사용하는 어빌리티 시스템을 설계했다.

  ***어빌리티, 액션, 타임라인의 책임 분리***

  어빌리티가 개별 동작의 구현과 실행 시점, 실행 상태 관리를 모두 담당할 경우 어빌리티에 많은 책임이 집중된다.  
  이에 어빌리티는 생명주기를 담당하고, 구체적인 동작의 구현을 담당하는 '액션', 개별 액션의 실행 흐름을 관리하는 '액션 타임라인'으로 책임을 분리했다.

  <img src="https://github.com/user-attachments/assets/11d27a7b-9fc8-4e7a-a86f-921b424cb815" alt="어빌리티, 액션, 타임라인의 책임 분리">

  ***액션의 구현과 조합 방식***

  액션은 어빌리티의 개별 동작을 구현하는 역할로 `UObject` 기반의 베이스 클래스 `UURAbilityAction`을 상속받는다.

  액티브 어빌리티에서 배열로 관리하며 BP에서 액션의 종류와 실행 시점, 개별 동작에 필요한 파라미터를 설정할 수 있도록 했다.

  이를 통해 동일한 실행 구조에서 액션의 종류와 설정값을 변경하는 것만으로 서로 다른 동작을 가지는 스킬을 제작할 수 있다.

  <img src="https://github.com/user-attachments/assets/c740926d-3ace-41b6-ada6-31074784ab45" alt="스킬별 액션 조합 예시">

  <img src="https://github.com/user-attachments/assets/33be16db-2ec1-440b-8611-a44d87be7987" alt="Blueprint 액티브 어빌리티 구성 예시" width="800">

  *액션 조합을 통한 액티브 어빌리티 구성 예시*

  초기엔 `struct`를 기반으로 하여 `TInstancedStruct`를 이용해 관리했지만, `UObject` 기반으로 변경하여 BP를 이용해 새로운 액션을 만들고 빠르게 테스트 및 검증이 가능하도록 개선했다.

  ***액션 타임라인을 통한 액션의 실행 및 상태 관리***

  액션 타임라인은 개별 액션의 실행과 실행 상태를 관리한다.

  어빌리티의 생명주기에 종속되도록 어빌리티 태스크로 구현하여, 어빌리티가 취소되거나 종료되면 타임라인도 함께 종료되도록 했다.

  타임라인은 태스크의 시작 시간을 기준으로 경과 시간을 계산하고, 각 액션의 설정된 시작 시점에 해당 액션을 실행한다.  
  이를 통해 액션의 순차적인 실행뿐만 아니라 여러 액션을 동시에 진행할 수 있도록 했다.

  액션은 실행되면 실행 결과를 반환하며, 비동기 액션일 경우 동작을 수행하는 어빌리티 태스크를 함께 반환한다.  
  타임라인은 액션의 실행 결과와 어빌리티 태스크의 완료/실패 이벤트를 통해 각 액션의 진행 상태를 Pending, Running, Completed, Failed로 관리한다.

  <img src="https://github.com/user-attachments/assets/45b3c640-56bc-4ee1-ad5a-9e77efd7dba5" alt="타임라인 실행 구조 예시">

  *타임라인 실행 구조 예시*

  또한 액션별로 실패 정책을 두어 실행 실패 시 중요도에 따라 타임라인을 중단하거나 나머지 액션의 실행을 계속하도록 설정할 수 있게 했다.

  ***데이터 기반 구조의 효과와 한계 보완***

  개발 과정에서 신규 플레이어 캐릭터를 추가하며 액티브 어빌리티 5종을 C++ 추가 구현 없이 기존 액션의 조합만으로 구현했다.  
  이를 통해 공통 동작과 개별 동작 구현의 분리가 신규 스킬 제작에 필요한 작업 범위를 줄이는 데 효과적임을 확인했다.

  다만 정의된 액션의 조합에 의존하는 구조는 스킬의 다양성을 제한할 수 있다.  
  이를 보완하기 위해 BP를 통해 새로운 액션을 빠르게 구현하고 검증할 수 있도록 했으며, 어빌리티에서 스킬 고유의 동작을 직접 구현할 수 있는 커스텀 액션을 제공했다.

  이를 통해 데이터 기반 구조의 생산성을 유지하면서도 정형화된 액션의 조합만으로 구현하기 어려운 스킬에 대응할 수 있도록 했다.

  _관련 코드_
  - [URAbilityActionBase](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Combat/AbilityAction/URAbilityActionBase.h): 액션 베이스 구조체
  - [AbilityActionTask](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/AbilitySystem/AbilityTask/AbilityActionTask/AbilityActionTask.h): 비동기 액션의 어빌리티 태스크 베이스 클래스
  - [UAbilityTask_AbilityActionTimeline](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/AbilitySystem/AbilityTask/AbilityTask_AbilityActionTimeline.h): 액션 타임라인 어빌리티 태스크 클래스

- ### 클라이언트 예측 기반 어빌리티의 네트워크 지연 보정

  액티브 어빌리티는 `LocalPredicted` 정책을 사용해 클라이언트가 서버의 응답을 기다리지 않고 활성화된다.  
  서버에서는 네트워크 지연으로 클라이언트보다 어빌리티가 늦게 활성화되고 액션 타임라인이 늦게 시작된다.

  이에 따라 클라이언트와 서버에서 타격 판정과 같은 액션 시점에 차이가 발생한다.  
  서버에서 타임라인의 시작 시간을 지연 시간만큼 보정하여 액션 시점의 차이를 줄이는 방식을 구현해 이 차이를 줄이고자 했다.

  <img src="https://github.com/user-attachments/assets/e9d2f0f7-a26f-4589-9c07-1452600eeb2e" alt="지연 보정 방식 비교">

  결과적으로 서버에서 클라이언트가 의도한 시점에 액션이 실행되고, 서버에 접속한 다른 클라이언트에 복제된다.

  <img src="https://github.com/user-attachments/assets/3577b486-2f4f-4b12-89b7-b990fed84d27" alt="지연 보정 결과" width="800">

  *지연 보정 결과*

  보정이 없을 경우 다른 클라이언트에서는 아직 Windup을 진행 중이지만, 보정을 적용할 경우 애니메이션이 동기화되고, 타이밍에 맞춰 타격이 진행된 것을 확인할 수 있다.

  ***보정 시간 계산 A안: 평균 RTT 기반 보정***

  서버에서 측정한 평균 왕복 지연 시간(RTT)의 절반을 타임라인의 경과 시간으로 설정하고 타임라인을 시작한다.

  구현이 간단하지만, 어빌리티 활성화의 지연을 반영하는 것은 아니라 급격한 네트워크 지연 변화가 있을 경우, 보정 정확도가 떨어질 수 있다.

  ***보정 시간 계산 B안: 클라이언트의 실행 시간 기반 보정***

  1. 클라이언트는 액션 타임라인 시작 시점에 서버 시간(`GetServerWorldTimeSeconds()`)을 `TargetData`에 담아 서버에 전달한다.
  2. 서버는 해당 데이터를 수신한 후 현재 서버 시간과의 차이를 구한다.
  3. 구한 값의 절반을 타임라인의 경과 시간으로 설정하고 타임라인을 시작한다.

  여기서 클라이언트가 보내는 서버 시간에는 시간 동기화 과정에서 수신 지연에 따른 실제 서버 시간과의 오차가 있다.  
  따라서 서버에서 계산한 시간 차이에는 해당 오차가 포함되어 있다.  
  이 값을 정확히 알 수 없기에 절반을 사용하여 어빌리티 활성화의 지연을 일부 반영할 수 있다.

  다만 클라이언트가 추정하는 서버 시간과 실제 서버 시간의 오차에 따라 보정 품질이 영향을 받는다는 한계가 있고, 어빌리티 내에서 별도의 `TargetData` 전송과 수신 대기 과정이 필요하다.

  ***보정 방식별 정확도 비교 테스트***

  A안과 B안의 지연 보정 정확도를 비교하기 위해 동일한 어빌리티 활성화에 대해 A/B 보정 방식의 액션 시점 오차를 각각 100회 측정하는 테스트를 진행했다.

  B안의 의도는 실제 어빌리티 활성화의 지연을 반영하기 위함이므로 패킷 랙의 Min/Max 값을 넓게 두어 지연의 편차가 큰 환경을 테스트 케이스로 삼았다.

  | 항목(평균) | A안 보정량 | A안 오차 | A안 절대 오차 | B안 보정량 | B안 오차 | B안 절대 오차 |
  | --- | ---: | ---: | ---: | ---: | ---: | ---: |
  | 지연 편차 적음 | 159.610 | +5.615 | 5.847 | 176.128 | -10.904 | 10.904 |
  | 지연 편차 큼 | 194.553 | +14.406 | 27.879 | 211.025 | -1.974 | 11.296 |

  ※ 단위: ms  
  ※ 지연 편차 적음: PktLag 150, PktIncomingLag 150 | 지연 편차 큼: PktLag 50\~250, PktIncomingLag 50\~250  
  ※ 오차는 PlatformTime을 통해 역산한 실제 서버 시간 기준  

  A안은 지연 편차가 적은 환경에 비해 지연 편차가 큰 환경에서 평균 절대 오차가 약 4.77배 증가했다. (5.847 ms → 27.879 ms)  
  반면에 B안은 두 환경에서 차이가 크지 않았는데, 이를 통해 B안은 의도대로 개별 어빌리티 활성화의 지연이 반영되는 이점이 있음을 확인했다.

  ***평균 RTT 기반 보정 방식의 채택 근거***

  테스트 결과 지연 편차가 큰 환경에서는 확실히 B안이 더 높은 정확도를 보였지만, 평균 절대 오차 차이인 16.6 ms는 60 FPS 환경에서 1프레임 수준으로 차이가 크지는 않았다.

  또한 B안의 클라이언트가 보낸 시간은 신뢰성이 떨어져 추가적인 검증 혹은 제한이 필요하다.  
  의도적으로 조작된 시간을 보내 서버상에서 더 빨리 액션을 실행하도록 하여 이득을 보는 상황을 방지하고자 `RTT / 2`를 상한으로 두었는데, 이는 B가 가진 이점을 희석시키는 결과가 된다. (테스트에서는 제한을 두지 않음)

  결과적으로 B안은 시간을 주고받기 위해 추가적인 비용을 사용하는 것에 비해 이점이 적다고 판단했다.

  또한 엔진 레벨에서 `GameState`가 설정하는 서버 시간의 오차에 영향을 받는 점, 어빌리티 활성화와 `TargetData` 전송이 같은 패킷에 담겨 전달된다는 보장이 없는 점, 구조적으로 복잡성을 가지는 점 등을 이유로 비교적 구현이 간단하고, 예측된 결과를 가질 수 있는 A안을 선택했다.

  ***액션별 지연 보정***

  타임라인은 각 액션의 시작 시간에 맞춰 액션을 실행하지만, 네트워크 지연과 프레임 지연으로 실제 실행 시점이 의도한 시간보다 늦어질 수 있다.

  이를 보완하기 위해 타임라인에서 액션을 시작할 때 경과 시간을 액션에 전달하고, 각 액션에서 고유의 방식으로 보정하도록 했다.

  | 액션 | 설명 |
  | --- | --- |
  | MeleeTrace | 밀린 타격 회차를 한 프레임에 처리한다. 다단히트 시 누적된 여러 회차가 한 프레임에 처리될 수 있는 문제가 있다. |
  | PlayMontageAndWait | 정책에 따라 AnimMontage의 실행 속도를 조절하거나, 시작 시간을 설정해 중간 부분부터 실행한다. |

  *보정 예시*

  ***네트워크 지연 보정의 한계***

  액션의 선딜레이(Windup)가 짧아 서버가 수신하기 전 이미 발생한 액션은 보정 효과를 온전히 받을 수 없다.  
  `Server-side Rewind`로 보완할 수 있겠으나 비용과 구현 공수가 많이 들 것으로 예상되어 배제했다.

  타격(액션 실행)이 클라이언트가 의도한 시간에 진행되더라도 타격 피드백은 `PktIncomingLag`으로 인해 늦게 발생한다.  
  해결을 위해 타격 피드백도 예측하여 표시할 수 있겠으나 충분한 R&D와 개발팀의 합의가 필요하다고 생각한다. [참고 영상](https://youtu.be/HSRo7TAV4T4?si=RitudFUIMAamb3A0)

  _관련 코드_
  - [UURGameplayAbility_ActiveAbility::ActionAbility()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/AbilitySystem/GameplayAbility/URGameplayAbility_ActiveAbility.cpp#L951): 클라이언트에서의 시간 전송과 서버에서의 수신 대기 함수
  - [UURGameplayAbility_ActiveAbility::ValidateActionTimeTargetData()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/AbilitySystem/GameplayAbility/URGameplayAbility_ActiveAbility.cpp#L994): 서버에서 시간 수신 후 지연 시간 설정 및 액션 타임라인 실행 함수

### 전투 시스템

멀티플레이 환경에서 전투 결과의 신뢰성을 위해 실제 충돌 판정과 피해 효과(GameplayEffect) 적용은 권한이 있는 서버에서만 수행한다.

`IURDamageableInterface`를 전투 대상으로 하며, ASC가 있는 대상은 GE를 전달하고, 프랍과 같이 ASC가 없는 대상은 인터페이스의 `NativeTakeDamage()` 함수를 구현해 피해를 처리한다.

- ### 물리 쿼리와 범위 필터링을 통한 다양한 공격 범위 지원

  RPG 게임의 다양한 범위 공격을 구현하기 위해 원, 부채꼴, 도넛, 도넛 부채꼴, 사각형 형태의 충돌 판정을 구현했다.

  엔진에서 제공하는 기본 충돌 형태만으로는 부채꼴이나 도넛 등의 공격 범위를 표현하기 어렵다.  
  이에 `OverlapMultiByChannel()`을 이용해 1차적으로 후보를 검출하고, 검출된 후보에 대해 각 공격 범위에 따른 조건을 추가로 검사해 대상을 필터링한다.

  물리 쿼리는 대상이 범위에 걸치기만 해도 검출되므로, 추가 검사를 할 때도 대상의 충돌체 크기를 고려하여 범위에 일부라도 걸치면 검출되도록 해서 판정 기준에 일관성을 유지했다.

  반대로 기획 의도에 따라 범위 안에 원점이 있을 때만 검출되도록 할 수 있다.  
  이 경우 마찬가지로 일관성을 위해 1차 검출된 후보에서 원점이 범위 밖에 있는 대상을 제외해야 한다.

  <img src="https://github.com/user-attachments/assets/d74f73f3-192f-47b0-af50-1fc471f8dcaa" alt="물리 쿼리와 기하학적 판정을 통한 부채꼴 형태의 충돌 판정">

  *물리 쿼리와 기하학적 판정을 통한 부채꼴 형태의 충돌 판정*

  범위 모양은 `FURColliderShape`를 상속한 구조체로 정의하고, `TInstancedStruct`를 통해 액션 데이터에서 충돌 모양과 파라미터를 설정하도록 했다.  
  이를 통해 동일한 액션에서 데이터 설정만으로 다양한 형태의 공격 범위를 사용할 수 있도록 했다.

  <img src="https://github.com/user-attachments/assets/927dc560-5f29-4447-9115-05291ac3c492" alt="다양한 형태의 충돌 판정 디버그 이미지" width="800">

  *다양한 형태의 충돌 판정 디버그 이미지*

  ***수평 거리에 따른 판정 문제와 Cylinder 충돌 판정***

  사각형을 제외한 공격 범위는 1차적으로 `OverlapMultiByChannel()`에서 공격 반지름 내에 있는 대상을 후보로 검출한다.

  이때 Sphere를 사용하면 중심과 수평 거리가 멀어질수록 검출 높이가 좁아져, 동일한 높이에 있는 대상도 수평 거리에 따라 검출 여부가 달라진다.  
  이는 3D 게임에서의 정상 동작일 수도 있지만 프로젝트에서 의도한 형태는 아니었다.

  이를 해결하기 위해 허용 높이를 별도의 파라미터로 두고, 해당 값을 통해 Capsule 형태로 후보를 검출한 후 높이 검사를 수행하여 위아래 반구 영역을 제외하는 Cylinder 형태의 충돌 판정을 구현했다.

  <img src="https://github.com/user-attachments/assets/e0319dff-0128-47fb-8d61-9262ef020ea0" alt="Sphere에서의 문제와 Cylinder 형태의 판정 설명 이미지" width="800">

  *Sphere에서의 문제와 Cylinder 형태의 판정 설명 이미지*

  높이 검사에서도 일관성을 위해 대상의 충돌체 크기를 고려하여 일부라도 걸치면 검출되게 처리했다.

  _관련 코드_
  - [URColliderShape](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Collisions/URColliderShape.h): 공격 범위 정의
  - [UURCollisionBlueprintLibrary::GetDamageableActors()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/BlueprintLibrary/URCollisionBlueprintLibrary.cpp#L152): Shape을 통한 공격 대상 검출 함수

- ### 최대 타격 대상 수 제한과 우선순위 기반 대상 선정

  레퍼런스 게임과 같이 범위 공격에 최대 타격 대상 수를 설정할 수 있도록 구현했다.

  단순히 검출 순서, 거리 순서대로 대상을 선택하면 사용자가 명시적으로 지정한 타겟이 제외되거나, 다단히트 공격에서 매 회차마다 타격 대상이 달라질 수 있다.

  이를 방지하기 위해 다음 우선순위를 통해 타격 대상을 선정한다.

  | 우선순위 | 대상 | 의도 |
  | ---: | --- | --- |
  | 1 | 어빌리티 활성화 시 지정한 타겟 | 사용자가 명시적으로 지정한 대상을 우선 타격한다. |
  | 2 | 이전 타격 회차에서 처리한 대상 | 다단히트 중 타격 대상이 매번 바뀌지 않도록 한다. |
  | 3 | 그 외 범위 내 대상 | 남은 타격 대상 수를 채운다. |

  > 우선순위가 높더라도 현재 타격에 검출된 대상만 선정한다.

  _관련 코드_
  - [UURCombatBlueprintLibrary::ResolveTargets()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/BlueprintLibrary/URCombatBlueprintLibrary.cpp#L52): 우선순위를 통한 타격 대상 선정 함수

- ### GameplayEffect 적용과 피격 처리

  ***SetByCaller를 이용한 GameplayEffect 적용***

  하나의 효과에 수치별로 별도의 GE를 생성하지 않고 사용할 수 있도록 GE 클래스와 `SetByCaller` 태그 및 값을 관리하는 구조체를 만들었다.

  이를 하나의 액션에서 대미지와 함께 여러 부가 효과를 부여할 수 있도록 배열로 관리했다.  
  타격하여 GE를 적용할 배열을 순회하며 설정한 `SetByCaller` 태그에 값을 설정한다.

  <img src="https://github.com/user-attachments/assets/f38283ac-dfa5-40b5-9d20-4601a8ec85c5" alt="타격 시 전달할 GE 설정 예시 이미지">

  *타격 시 전달할 GE 설정 예시 이미지*

  ***GameplayEffectContext 확장을 통한 추가 정보 전달***

  피격 Gameplay Cue 태그와 대미지 표시에서 치명타 여부를 구분하기 위해 피격자에게 추가적인 값을 전달해야 했다.

  이를 위해 `FGameplayEffectContext`를 상속해 추가 정보를 담는 `FURHitGameplayEffectContext`를 만들어 사용했다.

  또한 다수의 대상에게 공격을 할 때 치명타 여부 등의 정보가 대상마다 달라질 수 있도록 타격 처리 시 Context를 타격 대상별로 복제하도록 했다.

  ***ExecutionCalculation을 통한 피해 계산 및 적용***

  공격자와 피격자의 스탯(Attribute)을 기반으로 대미지 계산을 하기 위해 `ExecutionCalculation`을 이용했다.

  공격의 대미지 계수는 공격 GE에 `SetByCaller`로 전달한다.

  피해량의 적용은 `Lyra 프로젝트`를 참고해 피해량을 `HealthSet`의 메타 어트리뷰트 `DamageTaken`에 저장하고 `PostGameplayEffectExecute()`에서 실제 체력을 변경하도록 했다.

  _관련 코드_
  - [UURCombatBlueprintLibrary::Hit()](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/BlueprintLibrary/URCombatBlueprintLibrary.cpp#L167): FURHitEffect를 이용한 GE 부여 등 타격 처리
  - [URDamageExecutionCalculation](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/AbilitySystem/GameplayEffect/Calculation/URDamageExecutionCalculation.h): 대미지 계산 클래스

- ### 적 AI와 어그로 관리

  ***Behavior Tree 기반 적 AI 제어***

  <img src="https://github.com/user-attachments/assets/4c3da194-ae7c-43cd-99dd-72f3ef6eaa40" alt="Behavior Tree 구성 이미지" width="800">

  *Behavior Tree 구성 이미지*

  순찰, 탐지(선공), 추적, 전투, 귀환 Task를 BP로 구현했다.

  전투에서 기본적으로 액티브 어빌리티를 우선순위에 따라 사용하도록 하고, 보스처럼 일정 공격 패턴이 있는 적을 위해 어빌리티의 사용 순서를 명시적으로 지정할 수 있는 `UAIAbilityOrderSet`을 구현했다.

  ***피해량 기반 어그로 관리***

  적의 공격 대상을 관리하기 위해 피격 이벤트를 받아 공격자별 어그로를 누적하는 컴포넌트를 구현했다.

  기본적으로 피해량을 기반으로 누적하는데, 탱커 역할의 캐릭터를 더 공격할 수 있도록 캐릭터 스탯으로 `AggroMultiplier`를 두어 피해량에 곱해 어그로를 누적했다.

  _관련 코드_
  - [URAggroComponent](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Character/URAggroComponent.h): 어그로 관리 컴포넌트 클래스

### 아키텍처

- ### 캐릭터 선택 정보 전달과 서버에서의 캐릭터 생성

  로비에서 선택한 캐릭터 정보를 게임 레벨로 전달하고, 서버에서 해당 캐릭터를 생성하도록 구현했다.

  <img src="https://github.com/user-attachments/assets/d0565ce3-901d-4c84-957c-36213b4b7bfc" alt="캐릭터 선택 정보 전달과 서버에서의 캐릭터 생성 시퀀스 다이어그램" width="800">

  *시퀀스 다이어그램*

  1. 선택한 캐릭터 ID는 레벨 이동 후에도 유지할 수 있도록 클라이언트의 `GameInstance`에 저장한다.
  2. 게임 서버의 `GameMode`는 `OnPostLogin()`에서 `PlayerController`를 통해 클라이언트에 캐릭터 ID를 요청한다.
  3. 클라이언트는 `GameInstance`에 저장된 ID를 서버 RPC로 전달하며, 서버는 유효성을 검사한 후 `PlayerState`에 저장한다.
  4. 이후 `GameMode`가 `RestartPlayer()`를 호출하여 `PlayerState`에 저장된 ID에 대응하는 캐릭터를 생성한다.

- ### PlayerState에서 플레이어의 AbilitySystemComponent 소유

  플레이어 캐릭터가 사망하여 액터가 사라져도 사망 상태를 유지할 수 있어야 한다.  
  또한 플레이어 캐릭터가 리스폰되더라도 쿨다운 등의 상태를 유지할 수 있어야 한다.

  이를 위해 ASC를 PlayerState에서 소유하도록 구성했다. 적 캐릭터는 이 기능이 필요 없으므로 캐릭터가 직접 ASC를 소유한다.  
  소유 주체는 다르더라도 공통 기능을 함께 사용할 수 있도록 플레이어 캐릭터와 적 캐릭터는 `URASCCharacter`를 상속받는다.

  ***AbilitySystemComponent 소유 주체에 따른 공격자 식별 문제***

  GE 적용 시 Context는 공격 주체인 `Instigator`와 실제 효과를 발생시킨 객체인 `EffectCauser`를 제공한다.  
  여기서 공격자 캐릭터가 직접 공격하지 않고 투사체같이 별도의 액터를 통해 공격할 경우 `EffectCauser`는 액터가 된다.

  공격자 캐릭터를 구하기 위해 `Instigator`를 사용할 경우 플레이어는 `PlayerState`, 적은 `Character`가 되어 사용할 때 분기 처리가 필요하다.

  적의 어그로 관리 컴포넌트에선 이 문제로 인해 `Instigator`가 ASC를 가지고 있을 경우, `AvatarActor`를 가져와 공격자로 설정한다.

  _관련 코드_
  - [URGamePlayerState](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Player/URGamePlayerState.h): 플레이어의 ASC를 관리하는 플레이어 스테이트 클래스
  - [URASCCharacter](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/Character/URASCCharacter.h): ASC를 가진 캐릭터의 공통 기능을 담당하는 캐릭터 클래스

- ### LocalPlayerSubsystem과 AHUD를 통한 UI 관리

  `ULocalPlayerSubsystem`을 상속한 `UURUISubsystem`을 구현해 UI 매니저의 역할로 사용한다.  
  RootWidget과 UI 레이어를 관리하며, 토스트 메시지, 팝업 생성/제거 등 공통 UI 기능을 담당한다.  
  이는 어느 레벨에서 UI를 사용하든 일관된 처리를 보장하고 레이어의 관리를 수월하게 하기 위함이다.

  `UURUISubsystem`의 책임이 거대해지는 것을 막기 위해 `AHUD`를 해당 레벨의 전용 UI 매니저 역할로 사용한다.  
  프로젝트에서는 게임 레벨에서 `AURGameHUD`가 인게임 HUD, 타겟 인디케이터, 대미지 표시 위젯 등의 생성과 관리를 담당한다.

  _관련 코드_
  - [URUISubsystem](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/UI/URUISubsystem.h): UI 관리 로컬 플레이어 서브 시스템 클래스
  - [URGameHUD](https://github.com/expx2/ProjectUR/blob/main/Source/URGame/UI/HUD/URGameHUD.h): 게임 레벨 전용 UI 관리 클래스

## 포스트모템

언리얼 엔진의 GAS와 네트워크 기능을 활용하여, 클라이언트의 빠른 조작 반응성과 서버 권위의 전투를 함께 지원하는 멀티플레이 RPG를 구현하는 것을 목표로 프로젝트를 진행했습니다.

클라이언트 예측과 네트워크 지연 보정을 구현하는 과정에서, 반응성과 신뢰성 사이에서 균형을 잡고 서버와 클라이언트의 책임을 어떻게 구분하는지 고민하며 멀티플레이 구조 설계 경험을 쌓았습니다.

***조작 반응성과 신뢰성의 트레이드오프***

전투 판정은 권위 있는 서버에서만 수행하지만, 빠른 조작 반응성을 위해 자동 이동과 액션 실행을 클라이언트에서 먼저 처리하고, 서버에서 검증 및 보정하는 방식을 택했습니다.  
이 과정에서 어디까지 클라이언트를 신뢰할 수 있는지 그 범위를 결정하는 것이 어려웠습니다.

현재는 PvE 중심의 프로젝트이므로 반응성과 구현 복잡도를 고려해 클라이언트를 비교적 폭넓게 신뢰하는 방식으로 타협했지만, PvP 같은 경쟁 요소가 있는 환경에서는 서버 검증을 강화하고 클라이언트에 대한 신뢰를 더욱 엄격히 제한해야 한다고 생각합니다.
