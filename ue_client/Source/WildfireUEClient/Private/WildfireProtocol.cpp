#include "WildfireProtocol.h"

#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace WildfireUEClient {

namespace {

TSharedRef<FJsonObject> MakeMessageEnvelope(const FString& Type, const FString& Id, const TSharedRef<FJsonObject>& Payload) {
  TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
  Root->SetStringField(TEXT("protocol"), kBridgeProtocolVersion);
  Root->SetStringField(TEXT("type"), Type);
  Root->SetStringField(TEXT("id"), Id);
  Root->SetObjectField(TEXT("payload"), Payload);
  return Root;
}

FString SerializeJsonObject(const TSharedRef<FJsonObject>& Object) {
  FString Output;
  const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
    TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Output);
  FJsonSerializer::Serialize(Object, Writer);
  Writer->Close();
  return Output;
}

bool RequireStringField(const TSharedPtr<FJsonObject>& Object, const TCHAR* FieldName, FString& OutValue, FString& OutError) {
  if (!Object.IsValid() || !Object->TryGetStringField(FieldName, OutValue)) {
    OutError = FString::Printf(TEXT("missing string field '%s'"), FieldName);
    return false;
  }

  return true;
}

bool RequireNumberField(const TSharedPtr<FJsonObject>& Object, const TCHAR* FieldName, double& OutValue, FString& OutError) {
  if (!Object.IsValid() || !Object->TryGetNumberField(FieldName, OutValue)) {
    OutError = FString::Printf(TEXT("missing numeric field '%s'"), FieldName);
    return false;
  }

  return true;
}

bool RequireBoolField(const TSharedPtr<FJsonObject>& Object, const TCHAR* FieldName, bool& OutValue, FString& OutError) {
  if (!Object.IsValid() || !Object->TryGetBoolField(FieldName, OutValue)) {
    OutError = FString::Printf(TEXT("missing bool field '%s'"), FieldName);
    return false;
  }

  return true;
}

bool RequireObjectField(
  const TSharedPtr<FJsonObject>& Object,
  const TCHAR* FieldName,
  TSharedPtr<FJsonObject>& OutValue,
  FString& OutError
) {
  const TSharedPtr<FJsonObject>* ObjectField = nullptr;
  if (!Object.IsValid() || !Object->TryGetObjectField(FieldName, ObjectField) || ObjectField == nullptr || !ObjectField->IsValid()) {
    OutError = FString::Printf(TEXT("missing object field '%s'"), FieldName);
    return false;
  }

  OutValue = *ObjectField;
  return true;
}

bool ParseVec2(const TSharedPtr<FJsonObject>& Object, FVector2D& OutValue, FString& OutError) {
  double X = 0.0;
  double Y = 0.0;
  return RequireNumberField(Object, TEXT("x"), X, OutError) &&
         RequireNumberField(Object, TEXT("y"), Y, OutError) &&
         ([&]() {
           OutValue = FVector2D(X, Y);
           return true;
         })();
}

bool ParseBounds(const TSharedPtr<FJsonObject>& Object, FWildfireBounds2D& OutBounds, FString& OutError) {
  TSharedPtr<FJsonObject> MinObject;
  TSharedPtr<FJsonObject> MaxObject;
  return RequireBoolField(Object, TEXT("valid"), OutBounds.bValid, OutError) &&
         RequireObjectField(Object, TEXT("min"), MinObject, OutError) &&
         RequireObjectField(Object, TEXT("max"), MaxObject, OutError) &&
         ParseVec2(MinObject, OutBounds.MinM, OutError) &&
         ParseVec2(MaxObject, OutBounds.MaxM, OutError);
}

TSharedRef<FJsonObject> MakeVec2Object(const FVector2D& Value) {
  TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
  Object->SetNumberField(TEXT("x"), Value.X);
  Object->SetNumberField(TEXT("y"), Value.Y);
  return Object;
}

TSharedRef<FJsonObject> MakePolylineObject(const FVector2D& StartM, const FVector2D& EndM, const double WidthM) {
  TSharedRef<FJsonObject> Polyline = MakeShared<FJsonObject>();
  TArray<TSharedPtr<FJsonValue>> Points;
  Points.Add(MakeShared<FJsonValueObject>(MakeVec2Object(StartM)));
  Points.Add(MakeShared<FJsonValueObject>(MakeVec2Object(EndM)));
  Polyline->SetArrayField(TEXT("points"), Points);
  Polyline->SetNumberField(TEXT("width_m"), WidthM);
  return Polyline;
}

}  // namespace

bool ParseWireMessage(const FString& Line, FWildfireWireMessage& OutMessage, FString& OutError) {
  TSharedPtr<FJsonObject> Root;
  const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Line);
  if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) {
    OutError = TEXT("failed to parse JSON message");
    return false;
  }

  FString Protocol;
  if (!Root->TryGetStringField(TEXT("protocol"), Protocol) || Protocol != kBridgeProtocolVersion) {
    OutError = TEXT("unsupported or missing protocol version");
    return false;
  }

  if (!Root->TryGetStringField(TEXT("type"), OutMessage.Type) || !Root->TryGetStringField(TEXT("id"), OutMessage.Id)) {
    OutError = TEXT("message is missing type or id");
    return false;
  }

  FString CorrelationId;
  if (Root->TryGetStringField(TEXT("correlation_id"), CorrelationId)) {
    OutMessage.CorrelationId = CorrelationId;
  } else {
    OutMessage.CorrelationId.Reset();
  }

  const TSharedPtr<FJsonObject>* Payload = nullptr;
  if (!Root->TryGetObjectField(TEXT("payload"), Payload) || Payload == nullptr || !Payload->IsValid()) {
    OutError = TEXT("message payload is missing or invalid");
    return false;
  }

  OutMessage.Payload = *Payload;
  return true;
}

bool ParseWelcomePayload(const TSharedPtr<FJsonObject>& Payload, FWildfireWelcomeMessage& OutMessage, FString& OutError) {
  return RequireStringField(Payload, TEXT("session_id"), OutMessage.SessionId, OutError) &&
         RequireStringField(Payload, TEXT("server_name"), OutMessage.ServerName, OutError) &&
         ([&]() {
           Payload->TryGetStringField(TEXT("frame_delivery"), OutMessage.FrameDelivery);
           return true;
         })();
}

bool ParseAttachedPayload(const TSharedPtr<FJsonObject>& Payload, FWildfireAttachedMessage& OutMessage, FString& OutError) {
  return RequireNumberField(Payload, TEXT("sim_time_s"), OutMessage.SimTimeSeconds, OutError) &&
         ([&]() {
           Payload->TryGetStringField(TEXT("frame_delivery"), OutMessage.FrameDelivery);
           return true;
         })();
}

bool ParsePongPayload(const TSharedPtr<FJsonObject>& Payload, FWildfirePongMessage& OutMessage, FString& OutError) {
  double ClientTimeSeconds = 0.0;
  if (Payload.IsValid() && Payload->TryGetNumberField(TEXT("client_time_s"), ClientTimeSeconds)) {
    OutMessage.ClientTimeSeconds = ClientTimeSeconds;
  } else {
    OutMessage.ClientTimeSeconds.Reset();
  }

  return RequireNumberField(Payload, TEXT("server_time_s"), OutMessage.ServerTimeSeconds, OutError);
}

bool ParseCommandAckPayload(const TSharedPtr<FJsonObject>& Payload, FWildfireCommandAckMessage& OutMessage, FString& OutError) {
  return RequireBoolField(Payload, TEXT("accepted"), OutMessage.bAccepted, OutError) &&
         RequireStringField(Payload, TEXT("label"), OutMessage.Label, OutError) &&
         RequireNumberField(Payload, TEXT("apply_time_s"), OutMessage.ApplyTimeSeconds, OutError) &&
         ([&]() {
           Payload->TryGetStringField(TEXT("reason"), OutMessage.Reason);
           return true;
         })();
}

bool ParseProtocolErrorPayload(
  const TSharedPtr<FJsonObject>& Payload,
  FWildfireProtocolErrorMessage& OutMessage,
  FString& OutError
) {
  return RequireStringField(Payload, TEXT("code"), OutMessage.Code, OutError) &&
         RequireStringField(Payload, TEXT("message"), OutMessage.Message, OutError);
}

bool ParseFramePayload(const TSharedPtr<FJsonObject>& Payload, FWildfireFrame& OutFrame, FString& OutError) {
  double Revision = 0.0;
  TSharedPtr<FJsonObject> SummaryObject;
  TSharedPtr<FJsonObject> FrameObject;
  if (!RequireNumberField(Payload, TEXT("revision"), Revision, OutError) ||
      !RequireObjectField(Payload, TEXT("summary"), SummaryObject, OutError) ||
      !RequireObjectField(Payload, TEXT("frame"), FrameObject, OutError)) {
    return false;
  }

  OutFrame.Revision = static_cast<uint64>(Revision);
  if (!RequireNumberField(SummaryObject, TEXT("sim_time_s"), OutFrame.Summary.SimTimeSeconds, OutError) ||
      !RequireNumberField(FrameObject, TEXT("sim_time_s"), OutFrame.SimTimeSeconds, OutError)) {
    return false;
  }

  double NumericField = 0.0;
  if (!RequireNumberField(SummaryObject, TEXT("active_tile_count"), NumericField, OutError)) return false;
  OutFrame.Summary.ActiveTileCount = static_cast<int32>(NumericField);
  if (!RequireNumberField(SummaryObject, TEXT("burning_cell_count"), NumericField, OutError)) return false;
  OutFrame.Summary.BurningCellCount = static_cast<int32>(NumericField);
  if (!RequireNumberField(SummaryObject, TEXT("burned_cell_count"), NumericField, OutError)) return false;
  OutFrame.Summary.BurnedCellCount = static_cast<int32>(NumericField);
  if (!RequireNumberField(SummaryObject, TEXT("burned_area_acres"), OutFrame.Summary.BurnedAreaAcres, OutError)) return false;
  if (!RequireNumberField(SummaryObject, TEXT("active_fireline_length_m"), OutFrame.Summary.ActiveFirelineLengthM, OutError)) return false;
  if (!RequireNumberField(SummaryObject, TEXT("queued_command_count"), NumericField, OutError)) return false;
  OutFrame.Summary.QueuedCommandCount = static_cast<int32>(NumericField);

  TSharedPtr<FJsonObject> BoundsObject;
  if (!RequireObjectField(FrameObject, TEXT("active_bounds_m"), BoundsObject, OutError) || !ParseBounds(BoundsObject, OutFrame.ActiveBoundsM, OutError)) {
    return false;
  }

  const TArray<TSharedPtr<FJsonValue>>* FrontSamples = nullptr;
  if (!FrameObject->TryGetArrayField(TEXT("front_samples"), FrontSamples) || FrontSamples == nullptr) {
    OutError = TEXT("frame payload is missing front_samples");
    return false;
  }

  OutFrame.FrontSamples.Reset();
  OutFrame.FrontSamples.Reserve(FrontSamples->Num());
  for (const TSharedPtr<FJsonValue>& SampleValue : *FrontSamples) {
    const TSharedPtr<FJsonObject> SampleObject = SampleValue.IsValid() ? SampleValue->AsObject() : nullptr;
    if (!SampleObject.IsValid()) {
      OutError = TEXT("front sample entry is not an object");
      return false;
    }

    TSharedPtr<FJsonObject> PositionObject;
    FWildfireFrontSample Sample;
    if (!RequireObjectField(SampleObject, TEXT("world_position_m"), PositionObject, OutError) ||
        !ParseVec2(PositionObject, Sample.WorldPositionM, OutError) ||
        !RequireNumberField(SampleObject, TEXT("intensity_kwpm"), Sample.IntensityKwpm, OutError) ||
        !RequireNumberField(SampleObject, TEXT("ros_mps"), Sample.RosMps, OutError)) {
      return false;
    }

    OutFrame.FrontSamples.Add(Sample);
  }

  return true;
}

FString MakeHelloMessage(const FString& Id, const FString& ClientName) {
  const TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();
  Payload->SetStringField(TEXT("client_name"), ClientName);
  return SerializeJsonObject(MakeMessageEnvelope(TEXT("hello"), Id, Payload));
}

FString MakeAttachMessage(const FString& Id, const bool bIncludeTilePayloads) {
  const TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();
  Payload->SetBoolField(TEXT("include_tile_payloads"), bIncludeTilePayloads);
  return SerializeJsonObject(MakeMessageEnvelope(TEXT("attach"), Id, Payload));
}

FString MakePingMessage(const FString& Id, const double ClientTimeSeconds) {
  const TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();
  Payload->SetNumberField(TEXT("client_time_s"), ClientTimeSeconds);
  return SerializeJsonObject(MakeMessageEnvelope(TEXT("ping"), Id, Payload));
}

FString MakeIgnitePointCommandMessage(const FString& Id, const FVector2D& CenterM, const double RadiusM, const FString& Label) {
  const TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();
  Payload->SetStringField(TEXT("command_type"), TEXT("ignite_point"));
  Payload->SetObjectField(TEXT("center_m"), MakeVec2Object(CenterM));
  Payload->SetNumberField(TEXT("radius_m"), RadiusM);
  Payload->SetStringField(TEXT("label"), Label);
  return SerializeJsonObject(MakeMessageEnvelope(TEXT("submit_command"), Id, Payload));
}

FString MakeDozerLineCommandMessage(
  const FString& Id,
  const FVector2D& StartM,
  const FVector2D& EndM,
  const double WidthM,
  const FString& Label
) {
  const TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();
  Payload->SetStringField(TEXT("command_type"), TEXT("dozer_line"));
  Payload->SetObjectField(TEXT("line"), MakePolylineObject(StartM, EndM, WidthM));
  // Observer hotkeys use a strong but temporary line effect; these are client authoring defaults.
  Payload->SetNumberField(TEXT("barrier_strength"), 0.95);
  Payload->SetNumberField(TEXT("effectiveness_decay_s"), 8.0 * 3600.0);
  Payload->SetStringField(TEXT("label"), Label);
  return SerializeJsonObject(MakeMessageEnvelope(TEXT("submit_command"), Id, Payload));
}

}  // namespace WildfireUEClient
