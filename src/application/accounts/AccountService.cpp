#include "AccountService.h"

#include <stdexcept>

#include "IAccountRepository.h"
#include "../common/ApplicationUtils.h"
#include "../platforms/IPlatformRepository.h"

AccountService::AccountService(IAccountRepository &repository, IPlatformRepository &platformRepository)
    : repository_(repository), platformRepository_(platformRepository)
{
}

std::vector<Account> AccountService::getAllAccounts() const
{
    return repository_.findAll();
}

std::optional<Account> AccountService::getAccountByID(std::int64_t id) const
{
    return ServiceUtils::findEntityByID(repository_, id);
}

bool AccountService::isAccountNameValid(const std::string &name) const
{
    return !StringUtils::isBlank(name);
}

void AccountService::setAccountFields(Account &account, const Account &source) const
{
    if (!isAccountNameValid(source.name))
        throw std::invalid_argument("Account name cannot be empty.");

    if (!ServiceUtils::findEntityByID(platformRepository_, source.platformId).has_value())
        throw std::invalid_argument("Account platform was not found.");

    account.platformId = source.platformId;
    account.name = StringUtils::trim(source.name);
    account.username = StringUtils::trim(source.username);
    account.profileUrl = StringUtils::trim(source.profileUrl);
    account.externalId = StringUtils::trim(source.externalId);
}

Account AccountService::createAccount(const Account &sourceAccount)
{
    Account account;
    setAccountFields(account, sourceAccount);

    return ServiceUtils::createAndLoadEntity(
        repository_,
        "Created account could not be loaded.",
        account);
}

bool AccountService::updateAccount(const Account &sourceAccount)
{
    const auto existingAccount = ServiceUtils::findEntityByID(repository_, sourceAccount.id);

    if (!existingAccount.has_value())
        return false;

    Account account = existingAccount.value();
    setAccountFields(account, sourceAccount);  

    return repository_.update(account);
}

bool AccountService::deleteAccount(std::int64_t id) const
{
    if (id <= 0)
        return false;

    return repository_.remove(id);
}