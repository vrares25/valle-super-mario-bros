// Infrastructure check: GoogleMock can generate mocks. The link with VallE.Logic is covered by the logic tests
// (the Version placeholder it used to check was removed with the real API).

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace
{
	class INotificationReceiver
	{
	public:
		virtual ~INotificationReceiver() = default;
		virtual void OnNotified(int value) = 0;
	};

	class MockNotificationReceiver : public INotificationReceiver
	{
	public:
		MOCK_METHOD(void, OnNotified, (int value), (override));
	};
} // namespace

TEST(InfrastructureSmokeTest, GoogleMockVerifiesCalls)
{
	MockNotificationReceiver receiver;
	EXPECT_CALL(receiver, OnNotified(42)).Times(1);

	INotificationReceiver& asInterface = receiver;
	asInterface.OnNotified(42);
}
